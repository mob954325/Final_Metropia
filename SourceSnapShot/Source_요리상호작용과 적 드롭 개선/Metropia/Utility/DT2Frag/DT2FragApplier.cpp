/*
* [260805] DT2Fragment 툴 Applier 신규 작성
*/

/**
 * @date	2026-08-05
 */

#include "DT2FragApplier.h"

#if WITH_EDITOR

#include "AssetToolsModule.h"
#include "DataTableEditorUtils.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "Factories/BlueprintFactory.h"
#include "GameFramework/Actor.h"
#include "IAssetTools.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "DT2FragPlanner.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "ScopedTransaction.h"
#include "SourceControlHelpers.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "DT2FragLog.h"
#include "DT2FragToolParams.h"

#define LOCTEXT_NAMESPACE "DT2FragApplier"

bool FDT2FragApplier::InjectCell(void* Container, const UStruct* Struct, FName PropName,
                                 const FString& Cell, FString& OutError)
{
	if (!Container || !Struct)
	{
		OutError = TEXT("대상이 없다.");
		return false;
	}

	const FProperty* Prop = Struct->FindPropertyByName(PropName);
	if (!Prop)
	{
		OutError = FString::Printf(TEXT("'%s' 필드가 없다."), *PropName.ToString());
		return false;
	}

	if (Prop->HasAnyPropertyFlags(CPF_Transient))
	{
		OutError = FString::Printf(TEXT("'%s' 는 Transient 라 저장되지 않는다."), *PropName.ToString());
		return false;
	}

	void* Value = Prop->ContainerPtrToValuePtr<void>(Container);

	// FText 는 ImportText 를 태우면 로컬라이제이션 키가 깨진다.
	if (const FTextProperty* TextProp = CastField<FTextProperty>(Prop))
	{
		TextProp->SetPropertyValue(Value, FText::FromString(Cell));
		return true;
	}

	if (Prop->ImportText_Direct(*Cell, Value, nullptr, PPF_None) == nullptr)
	{
		OutError = FString::Printf(TEXT("'%s' 에 '%s' 를 넣을 수 없다. 타입이 맞지 않는다."),
			*PropName.ToString(), *Cell);
		return false;
	}

	return true;
}

UBlueprint* FDT2FragApplier::CreateItemBlueprint(const FString& AssetName,
                                                 const UDT2FragToolParams* Params,
                                                 FString& OutError)
{
	const FString PackagePath = Params->CreateFolder.Path;
	if (PackagePath.IsEmpty())
	{
		OutError = TEXT("에셋 생성 폴더가 지정되지 않았다.");
		return nullptr;
	}

	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

	const FString PackageName = FString::Printf(TEXT("%s/%s"), *PackagePath, *AssetName);

	// 디스크에 있지만 로드되지 않은 에셋도 잡아야 한다. FindObject 는 메모리만 보므로
	// 새 에디터 세션에서 BP_ITEM_001~027 같은 기존 에셋을 놓치고 덮어쓸 수 있다.
	if (FPackageName::DoesPackageExist(PackageName))
	{
		OutError = FString::Printf(TEXT("'%s' 가 디스크에 이미 존재한다."), *AssetName);
		return nullptr;
	}

	// 이번 세션에서 만들어졌지만 아직 저장되지 않은 에셋도 잡는다.
	const FString ObjectPath = FString::Printf(TEXT("%s.%s"), *PackageName, *AssetName);
	if (FindObject<UBlueprint>(nullptr, *ObjectPath))
	{
		OutError = FString::Printf(TEXT("'%s' 가 이미 메모리에 존재한다."), *AssetName);
		return nullptr;
	}

	UBlueprintFactory* Factory = NewObject<UBlueprintFactory>();
	Factory->ParentClass = AMetropiaItemActor::StaticClass();

	UObject* Created = AssetTools.CreateAsset(AssetName, PackagePath, UBlueprint::StaticClass(), Factory);
	UBlueprint* Blueprint = Cast<UBlueprint>(Created);
	if (!Blueprint)
	{
		OutError = FString::Printf(TEXT("'%s' 생성에 실패했다."), *AssetName);
	}
	return Blueprint;
}

FDT2FragReport FDT2FragApplier::Execute(const FDT2FragPlan& Plan, const UDT2FragToolParams* Params)
{
	FDT2FragReport Report;

	UDataTable* Catalog = Params ? Params->Catalog.LoadSynchronous() : nullptr;

	if (Plan.bBlocked || !Params || !Catalog || !Catalog->RowStruct
		|| !Catalog->RowStruct->IsChildOf(FInv_ItemCatalogRow::StaticStruct()))
	{
		Report.Add(EDT2FragGrade::Failed, NAME_None, TEXT("Plan"), TEXT("적용할 수 없는 계획이다."));
		Report.bAborted = true;
		return Report;
	}

	FScopedTransaction Transaction(LOCTEXT("ApplySheet", "시트 → Fragment 반영"));
	Catalog->Modify();

	TMap<FName, UBlueprint*> Resolved;
	TSet<UBlueprint*> DirtyBlueprints;
	FString Error;

	for (const FDT2FragAction& Action : Plan.Actions)
	{
		switch (Action.Type)
		{
		case EDT2FragActionType::CreateBlueprint:
		{
			UBlueprint* Created = CreateItemBlueprint(Action.NewValue, Params, Error);
			if (!Created)
			{
				Report.Add(EDT2FragGrade::Failed, Action.RowName, Action.NewValue, Error);
				break;
			}
			Resolved.Add(Action.RowName, Created);
			DirtyBlueprints.Add(Created);
			Report.Add(EDT2FragGrade::Created, Action.RowName, Action.NewValue, TEXT("BP 생성"));
			break;
		}

		case EDT2FragActionType::AddRow:
		{
			FDataTableEditorUtils::AddRow(Catalog, Action.RowName);
			Report.Add(EDT2FragGrade::Created, Action.RowName, Catalog->GetName(), TEXT("Row 추가"));
			break;
		}

		case EDT2FragActionType::LinkActorClass:
		{
			UBlueprint** Found = Resolved.Find(Action.RowName);
			uint8* RowMemory = Catalog->FindRowUnchecked(Action.RowName);
			if (!Found || !*Found || !RowMemory)
			{
				Report.Add(EDT2FragGrade::Failed, Action.RowName, Action.NewValue, TEXT("링크할 BP 나 Row 가 없다."));
				break;
			}

			FInv_ItemCatalogRow* Row = reinterpret_cast<FInv_ItemCatalogRow*>(RowMemory);
			Row->ItemActorClass = (*Found)->GeneratedClass;
			Report.Add(EDT2FragGrade::Success, Action.RowName, TEXT("ItemActorClass"), Action.NewValue);
			break;
		}

		case EDT2FragActionType::AddFragment:
		{
			UInv_ItemComponent* Component = FDT2FragPlanner::FindItemComponent(Catalog, Action.RowName);
			if (!Component)
			{
				Report.Add(EDT2FragGrade::Failed, Action.RowName,
					Action.FragmentStruct ? Action.FragmentStruct->GetName() : TEXT("Fragment"),
					TEXT("ItemActorClass 로 ItemComponent 를 찾지 못해 Fragment 를 처리할 수 없다."));
				break;
			}

			TArray<TInstancedStruct<FInv_ItemFragment>>& Fragments =
				Component->GetItemManifestMutable().GetFragmentsMutable();

			bool bFound = false;
			for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
			{
				if (Fragment.GetScriptStruct() == Action.FragmentStruct &&
					Fragment.Get().GetFragmentTag().MatchesTagExact(Action.FragmentTag))
				{
					bFound = true;
					break;
				}
			}

			if (!bFound)
			{
				Component->Modify();
				TInstancedStruct<FInv_ItemFragment>& New = Fragments.AddDefaulted_GetRef();
				New.InitializeAsScriptStruct(Action.FragmentStruct);
				New.GetMutable().SetFragmentTag(Action.FragmentTag);

				Report.Add(EDT2FragGrade::FragmentAdded, Action.RowName,
					Action.FragmentStruct->GetName(), Action.FragmentTag.ToString());

				if (UBlueprint* Owner = Cast<UBlueprint>(Component->GetOuter()->GetClass()->ClassGeneratedBy))
				{
					DirtyBlueprints.Add(Owner);
				}
				else
				{
					Report.Add(EDT2FragGrade::Failed, Action.RowName, Action.FragmentStruct->GetName(),
						TEXT("ItemActorClass 가 Blueprint 가 아니라 저장되지 않는다. 네이티브 클래스 CDO 를 수정했다."));
				}
			}
			break;
		}

		case EDT2FragActionType::InjectProperty:
		{
			if (Action.bTargetIsCatalogRow)
			{
				uint8* RowMemory = Catalog->FindRowUnchecked(Action.RowName);
				if (!RowMemory)
				{
					Report.Add(EDT2FragGrade::Failed, Action.RowName, Action.PropertyName.ToString(), TEXT("Row 가 없다."));
					break;
				}

				if (InjectCell(RowMemory, Catalog->RowStruct, Action.PropertyName, Action.NewValue, Error))
				{
					Report.Add(EDT2FragGrade::Success, Action.RowName, Action.PropertyName.ToString(), Action.NewValue);
				}
				else
				{
					Report.Add(EDT2FragGrade::Failed, Action.RowName, Action.PropertyName.ToString(), Error);
				}
				break;
			}

			UInv_ItemComponent* Component = FDT2FragPlanner::FindItemComponent(Catalog, Action.RowName);
			if (!Component)
			{
				Report.Add(EDT2FragGrade::Failed, Action.RowName, Action.PropertyName.ToString(),
					TEXT("ItemActorClass 로 ItemComponent 를 찾지 못해 Fragment 를 처리할 수 없다."));
				break;
			}

			TArray<TInstancedStruct<FInv_ItemFragment>>& Fragments =
				Component->GetItemManifestMutable().GetFragmentsMutable();

			for (TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
			{
				if (Fragment.GetScriptStruct() != Action.FragmentStruct ||
					!Fragment.Get().GetFragmentTag().MatchesTagExact(Action.FragmentTag))
				{
					continue;
				}

				Component->Modify();
				if (InjectCell(Fragment.GetMutableMemory(), Action.FragmentStruct,
					Action.PropertyName, Action.NewValue, Error))
				{
					Report.Add(EDT2FragGrade::Success, Action.RowName, Action.PropertyName.ToString(), Action.NewValue);

					if (UBlueprint* Owner = Cast<UBlueprint>(Component->GetOuter()->GetClass()->ClassGeneratedBy))
					{
						DirtyBlueprints.Add(Owner);
					}
					else
					{
						Report.Add(EDT2FragGrade::Failed, Action.RowName, Action.PropertyName.ToString(),
							TEXT("ItemActorClass 가 Blueprint 가 아니라 저장되지 않는다. 네이티브 클래스 CDO 를 수정했다."));
					}
				}
				else
				{
					Report.Add(EDT2FragGrade::Failed, Action.RowName, Action.PropertyName.ToString(), Error);
				}
				break;
			}
			break;
		}
		}
	}

	// BP 컴파일과 저장
	for (UBlueprint* Blueprint : DirtyBlueprints)
	{
		if (!IsValid(Blueprint))
		{
			continue;
		}

		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->CloseAllEditorsForAsset(Blueprint);

		// 방금 만든 BP 는 아직 디스크에 파일이 없어 경로가 빈 문자열이다.
		// 빈 경로로 부르면 조용한 no-op 이므로 건너뛴다. 신규 파일의 SVN add 는 저장 시점에 처리된다.
		const FString LocalPath = Blueprint->GetPackage()->GetLoadedPath().GetLocalFullPath();
		if (!LocalPath.IsEmpty())
		{
			USourceControlHelpers::CheckOutOrAddFile(LocalPath);
		}

		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Blueprint->MarkPackageDirty();
	}

	// 카탈로그 저장
	FDataTableEditorUtils::BroadcastPostChange(Catalog, FDataTableEditorUtils::EDataTableChangeInfo::RowData);
	const FString CatalogPath = Catalog->GetPackage()->GetLoadedPath().GetLocalFullPath();
	if (!CatalogPath.IsEmpty())
	{
		USourceControlHelpers::CheckOutOrAddFile(CatalogPath);
	}
	Catalog->MarkPackageDirty();

	UE_LOG(LogMetropiaSheetTool, Log, TEXT("적용 완료. 성공 %d / 실패 %d / 생성 %d / Fragment추가 %d"),
		Report.CountOf(EDT2FragGrade::Success),
		Report.CountOf(EDT2FragGrade::Failed),
		Report.CountOf(EDT2FragGrade::Created),
		Report.CountOf(EDT2FragGrade::FragmentAdded));

	return Report;
}

#undef LOCTEXT_NAMESPACE

#endif
