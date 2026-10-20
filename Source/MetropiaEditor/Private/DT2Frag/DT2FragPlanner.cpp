/*
* [260915] 대상 변수 목록이 비어 있으면 시트 헤더명으로 주입 계획 생성
*/
// @date 2026-09-15

/*
* [260914] 단순 카탈로그 전환 및 스키마 불필요 설정 제거
*/
// @date 2026-09-14

/*
* [260805] DT2Fragment 툴 Planner 신규 작성
*/

/**
 * @date	2026-08-05
 * @note	쓰기 API 를 include 하지 않는다. 아래 include 목록에 에디터 쓰기 헤더를 추가하지 말 것.
 */

#include "DT2FragPlanner.h"

#if WITH_EDITOR

#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Actor/Item/FMetropiaItemCatalog.h"
#include "DT2FragCsvParser.h"
#include "DT2FragLog.h"
#include "DT2FragMappingAsset.h"
#include "DT2FragToolParams.h"

bool FDT2FragPlanner::IsDefaultCell(const FString& Cell)
{
	const FString Trimmed = Cell.TrimStartAndEnd();
	return Trimmed.IsEmpty()
		|| Trimmed == TEXT("0")
		|| Trimmed == TEXT("None")
		|| Trimmed == TEXT("0.0");
}

FString FDT2FragPlanner::MakeBlueprintName(FName RowName)
{
	return FString::Printf(TEXT("BP_%s"), *RowName.ToString().ToUpper());
}

bool FDT2FragPlanner::ExportCurrentValue(const void* Container, const UStruct* Struct,
                                         FName PropName, FString& Out)
{
	Out.Reset();

	if (!Container || !Struct)
	{
		return false;
	}

	const FProperty* Prop = Struct->FindPropertyByName(PropName);
	if (!Prop)
	{
		return false;
	}

	const void* Value = Prop->ContainerPtrToValuePtr<const void>(Container);

	if (const FTextProperty* TextProp = CastField<FTextProperty>(Prop))
	{
		Out = TextProp->GetPropertyValue(Value).ToString();
		return true;
	}

	Prop->ExportTextItem_Direct(Out, Value, nullptr, nullptr, PPF_None);
	return true;
}

bool FDT2FragPlanner::IsSameAsCurrent(const void* Container, const UStruct* Struct,
                                      FName PropName, const FString& Cell)
{
	if (!Container || !Struct)
	{
		return false;
	}

	const FProperty* Prop = Struct->FindPropertyByName(PropName);
	if (!Prop)
	{
		return false;
	}

	const void* Current = Prop->ContainerPtrToValuePtr<const void>(Container);

	if (const FTextProperty* TextProp = CastField<FTextProperty>(Prop))
	{
		return TextProp->GetPropertyValue(Current).ToString() == Cell;
	}

	// 셀을 프로퍼티 타입으로 한 번 변환한 뒤 비교한다.
	void* Temp = FMemory::Malloc(Prop->GetSize(), Prop->GetMinAlignment());
	Prop->InitializeValue(Temp);

	bool bSame = false;
	if (Prop->ImportText_Direct(*Cell, Temp, nullptr, PPF_None) != nullptr)
	{
		bSame = Prop->Identical(Current, Temp, PPF_None);
	}

	Prop->DestroyValue(Temp);
	FMemory::Free(Temp);

	return bSame;
}

UInv_ItemComponent* FDT2FragPlanner::FindItemComponent(const UDataTable* Catalog, FName RowName)
{
	const uint8* RowMemory = Catalog ? Catalog->FindRowUnchecked(RowName) : nullptr;
	if (!RowMemory || !Catalog->RowStruct || !Catalog->RowStruct->IsChildOf(FMetropiaItemCatalog::StaticStruct()))
	{
		return nullptr;
	}

	const FMetropiaItemCatalog* Row = reinterpret_cast<const FMetropiaItemCatalog*>(RowMemory);
	if (!Row->ItemActorClass)
	{
		return nullptr;
	}

	AActor* CDO = Row->ItemActorClass->GetDefaultObject<AActor>();
	return IsValid(CDO) ? CDO->FindComponentByClass<UInv_ItemComponent>() : nullptr;
}

FDT2FragPlan FDT2FragPlanner::Analyze(const UDT2FragToolParams* Params, const FDT2FragSheet& Sheet)
{
	FDT2FragPlan Plan;

	// TSoftObjectPtr 이므로 여기서 한 번 해석한다. 이미 로드된 에셋이면 경로 확인만 한다.
	const UDT2FragMappingAsset* Mapping = Params ? Params->Mapping.LoadSynchronous() : nullptr;
	const UDataTable* Catalog = Params ? Params->Catalog.LoadSynchronous() : nullptr;

	if (!Params || !Mapping || !Catalog || !Catalog->RowStruct
		|| !Catalog->RowStruct->IsChildOf(FMetropiaItemCatalog::StaticStruct()))
	{
		Plan.Report.Add(EDT2FragGrade::Failed, NAME_None, TEXT("Params"), TEXT("입력이 부족하다."));
		Plan.bBlocked = true;
		return Plan;
	}

	if (Sheet.Headers.IsEmpty() || Sheet.Headers[0] != TEXT("RowName"))
	{
		Plan.Report.Add(EDT2FragGrade::Failed, NAME_None, TEXT("RowName"), TEXT("CSV 첫 번째 헤더는 RowName 이어야 한다."));
		Plan.bBlocked = true;
		return Plan;
	}

	// 여러 시트 행이 같은 BP 이름을 만들려는 경우를 잡는다.
	TSet<FString> PlannedBlueprintNames;

	for (const TMap<FString, FString>& SheetRow : Sheet.Rows)
	{
		const FString* IdCell = SheetRow.Find(TEXT("RowName"));
		if (!IdCell || IdCell->IsEmpty())
		{
			Plan.Report.Add(EDT2FragGrade::Failed, NAME_None, TEXT("RowName"), TEXT("RowName 셀이 비어 있다."));
			continue;
		}

		const FName RowName(**IdCell);
		const uint8* ExistingRow = Catalog->FindRowUnchecked(RowName);

		if (!ExistingRow)
		{
			const FString BlueprintName = MakeBlueprintName(RowName);
			if (PlannedBlueprintNames.Contains(BlueprintName))
			{
				Plan.Report.Add(EDT2FragGrade::Failed, RowName, BlueprintName,
					TEXT("같은 이름의 BP 를 두 번 만들려 한다."));
				continue;
			}
			PlannedBlueprintNames.Add(BlueprintName);

			FDT2FragAction& Create = Plan.Actions.AddDefaulted_GetRef();
			Create.Type = EDT2FragActionType::CreateBlueprint;
			Create.RowName = RowName;
			Create.NewValue = BlueprintName;

			FDT2FragAction& AddRowAction = Plan.Actions.AddDefaulted_GetRef();
			AddRowAction.Type = EDT2FragActionType::AddRow;
			AddRowAction.RowName = RowName;

			FDT2FragAction& Link = Plan.Actions.AddDefaulted_GetRef();
			Link.Type = EDT2FragActionType::LinkActorClass;
			Link.RowName = RowName;
			Link.NewValue = BlueprintName;

			Plan.Report.Add(EDT2FragGrade::Created, RowName, BlueprintName,
				TEXT("카탈로그에 없어 BP 와 Row 를 새로 만든다."));
		}

		const FMetropiaItemCatalog* TypedRow = reinterpret_cast<const FMetropiaItemCatalog*>(ExistingRow);

		// UInv_ItemComponent::GetItemManifest() 는 값 복사를 반환한다.
		// 임시 객체를 순회하면 안 되므로 이 행 처리 동안 살아 있을 지역 복사본을 하나 만든다.
		const UInv_ItemComponent* Component = FindItemComponent(Catalog, RowName);
		FInv_ItemManifest ManifestCopy;
		if (Component)
		{
			ManifestCopy = Component->GetItemManifest();
		}

		for (const FDT2FragMapping& Map : Mapping->Mappings)
		{
			const FString* Cell = SheetRow.Find(Map.SheetHeader);
			if (!Cell)
			{
				continue;
			}

			if (Map.bSkipWhenSourceIsDefault && IsDefaultCell(*Cell))
			{
				Plan.Report.Add(EDT2FragGrade::Skipped, RowName, Map.SheetHeader, TEXT("셀이 기본값이라 건너뜀."));
				continue;
			}

			if (Map.FragmentStruct)
			{
				const FInv_ItemFragment* Existing = nullptr;

				if (Component)
				{
					// 지역 복사본을 순회한다. GetFragmentsMutable 은 non-const 지역 객체에 부른다.
					for (const TInstancedStruct<FInv_ItemFragment>& Fragment : ManifestCopy.GetFragmentsMutable())
					{
						if (Fragment.GetScriptStruct() == Map.FragmentStruct &&
							Fragment.Get().GetFragmentTag().MatchesTagExact(Map.FragmentTag))
						{
							Existing = &Fragment.Get();
							break;
						}
					}
				}

				if (!Existing)
				{
					FDT2FragAction& AddFragment = Plan.Actions.AddDefaulted_GetRef();
					AddFragment.Type = EDT2FragActionType::AddFragment;
					AddFragment.RowName = RowName;
					AddFragment.FragmentStruct = Map.FragmentStruct;
					AddFragment.FragmentTag = Map.FragmentTag;

					Plan.Report.Add(EDT2FragGrade::FragmentAdded, RowName,
						Map.FragmentStruct->GetName(), Map.FragmentTag.ToString());
				}

				for (const FName& PropName : Map.GetResolvedTargetProperties())
				{
					FString OldValue;
					const bool bReadOld = Existing
						&& ExportCurrentValue(Existing, Map.FragmentStruct, PropName, OldValue);

					if (bReadOld && IsSameAsCurrent(Existing, Map.FragmentStruct, PropName, *Cell))
					{
						Plan.Report.Add(EDT2FragGrade::Skipped, RowName,
							PropName.ToString(), TEXT("값 변화 없음"));
						continue;
					}

					FDT2FragAction& Inject = Plan.Actions.AddDefaulted_GetRef();
					Inject.Type = EDT2FragActionType::InjectProperty;
					Inject.RowName = RowName;
					Inject.FragmentStruct = Map.FragmentStruct;
					Inject.FragmentTag = Map.FragmentTag;
					Inject.PropertyName = PropName;
					Inject.NewValue = *Cell;
					Inject.OldValueDisplay = OldValue;

					const bool bWiping = bReadOld && !OldValue.IsEmpty() && IsDefaultCell(*Cell);

					Plan.Report.Add(
						bWiping ? EDT2FragGrade::Warning : EDT2FragGrade::Success,
						RowName, PropName.ToString(),
						FString::Printf(TEXT("Fragment %s -> %s"),
							OldValue.IsEmpty() ? TEXT("(빈값)") : *OldValue,
							Cell->IsEmpty() ? TEXT("(빈값)") : **Cell));
				}
			}
		}

		// 시트 RowName 과 BP 의 ItemId 가 다르면 Row 가 엉뚱한 BP 를 가리키는 사고일 수 있다.
		if (Component)
		{
			if (const FInv_ItemIdentityFragment* Identity =
				ManifestCopy.GetFragmentOfType<FInv_ItemIdentityFragment>())
			{
				if (!Identity->GetItemId().IsNone() && Identity->GetItemId() != RowName)
				{
					Plan.Report.Add(EDT2FragGrade::Warning, RowName,
						Identity->GetItemId().ToString(),
						TEXT("BP 의 ItemId 가 시트 RowName 과 다르다. Row 가 엉뚱한 BP 를 가리키는지 확인한다."));
				}
			}
			else
			{
				Plan.Report.Add(EDT2FragGrade::Failed, RowName, TEXT("IdentityFragment"),
					TEXT("BP 에 IdentityFragment 가 없다. ItemId 조회가 전부 실패한다."));
			}
		}

		// ItemActorClass 가 비어 있으면 Fragment 에 도달할 수 없다. 링크 누락 후보로만 남긴다.
		if (TypedRow && !TypedRow->ItemActorClass)
		{
			Plan.Report.Add(EDT2FragGrade::LinkMissing, RowName, MakeBlueprintName(RowName),
				TEXT("ItemActorClass 가 비어 있어 Fragment 에 도달할 수 없다."));
		}
	}

	UE_LOG(LogMetropiaSheetTool, Log, TEXT("분석 완료. 액션 %d개 / 결과 %d건"),
		Plan.Actions.Num(), Plan.Report.Entries.Num());
	return Plan;
}

#endif
