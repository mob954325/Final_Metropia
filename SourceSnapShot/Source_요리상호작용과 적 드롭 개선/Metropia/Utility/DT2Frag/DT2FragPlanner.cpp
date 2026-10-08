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
#include "Upgrade/Inv_ItemCatalogTypes.h"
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
	if (!RowMemory)
	{
		return nullptr;
	}

	const FInv_ItemCatalogRow* Row = reinterpret_cast<const FInv_ItemCatalogRow*>(RowMemory);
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

	if (!Params || !Mapping || !Catalog)
	{
		Plan.Report.Add(EDT2FragGrade::Failed, NAME_None, TEXT("Params"), TEXT("입력이 부족하다."));
		Plan.bBlocked = true;
		return Plan;
	}

	// 여러 시트 행이 같은 BP 이름을 만들려는 경우를 잡는다.
	TSet<FString> PlannedBlueprintNames;

	for (const TMap<FString, FString>& SheetRow : Sheet.Rows)
	{
		const FString* IdCell = SheetRow.Find(Mapping->RowNameHeader);
		if (!IdCell || IdCell->IsEmpty())
		{
			Plan.Report.Add(EDT2FragGrade::Failed, NAME_None, Mapping->RowNameHeader, TEXT("RowName 셀이 비어 있다."));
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

		const FInv_ItemCatalogRow* TypedRow = reinterpret_cast<const FInv_ItemCatalogRow*>(ExistingRow);

		// 신규 행은 카탈로그에 DataType 이 없다. 시트에서 읽어야 DataTypeFilter 가 제대로 걸린다.
		// 그러지 않으면 NAME_None 이 되어, 새로 만드는 아이템은 필터가 겨냥하는 타입이어도 전부 제외된다.
		FName RowDataType = TypedRow ? TypedRow->DataType : NAME_None;
		if (!TypedRow)
		{
			for (const FDT2FragMapping& Map : Mapping->Mappings)
			{
				if (Map.CatalogField != TEXT("DataType"))
				{
					continue;
				}

				if (const FString* DataTypeCell = SheetRow.Find(Map.SheetHeader))
				{
					RowDataType = FName(**DataTypeCell);
				}
				break;
			}
		}

		// UInv_ItemComponent::GetItemManifest() 는 값 복사를 반환한다.
		// 임시 객체를 순회하면 안 되므로 이 행 처리 동안 살아 있을 지역 복사본을 하나 만든다.
		const UInv_ItemComponent* Component = FindItemComponent(Catalog, RowName);
		FInv_ItemManifest ManifestCopy;
		if (Component)
		{
			ManifestCopy = Component->GetItemManifest();
		}

		// SourceSheet 는 매핑에 없어도 기록한다. 시트별 처리 현황의 근거가 된다.
		// 이미 같은 값이면 액션을 만들지 않는다. 두 번째 실행부터 매번 17건이 뜨는 것을 막는다.
		if (!ExistingRow || !IsSameAsCurrent(ExistingRow, Catalog->RowStruct,
			TEXT("SourceSheet"), Mapping->SheetName))
		{
			FDT2FragAction& Source = Plan.Actions.AddDefaulted_GetRef();
			Source.Type = EDT2FragActionType::InjectProperty;
			Source.RowName = RowName;
			Source.bTargetIsCatalogRow = true;
			Source.PropertyName = TEXT("SourceSheet");
			Source.NewValue = Mapping->SheetName;
		}

		for (const FDT2FragMapping& Map : Mapping->Mappings)
		{
			if (Map.DataTypeFilter.Num() > 0 && !Map.DataTypeFilter.Contains(RowDataType))
			{
				Plan.Report.Add(EDT2FragGrade::Skipped, RowName, Map.SheetHeader, TEXT("DataTypeFilter 로 제외됨."));
				continue;
			}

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

			if (!Map.CatalogField.IsNone())
			{
				FString OldValue;
				const bool bReadOld = ExistingRow
					&& ExportCurrentValue(ExistingRow, Catalog->RowStruct, Map.CatalogField, OldValue);

				if (bReadOld && IsSameAsCurrent(ExistingRow, Catalog->RowStruct, Map.CatalogField, *Cell))
				{
					Plan.Report.Add(EDT2FragGrade::Skipped, RowName,
						Map.CatalogField.ToString(), TEXT("값 변화 없음"));
				}
				else
				{
					FDT2FragAction& Action = Plan.Actions.AddDefaulted_GetRef();
					Action.Type = EDT2FragActionType::InjectProperty;
					Action.RowName = RowName;
					Action.bTargetIsCatalogRow = true;
					Action.PropertyName = Map.CatalogField;
					Action.NewValue = *Cell;
					Action.OldValueDisplay = OldValue;

					// 값이 있던 필드를 빈 값으로 미는 것은 조용히 넘기면 안 된다.
					const bool bWiping = bReadOld && !OldValue.IsEmpty() && IsDefaultCell(*Cell);

					Plan.Report.Add(
						bWiping ? EDT2FragGrade::Warning : EDT2FragGrade::Success,
						RowName, Map.CatalogField.ToString(),
						FString::Printf(TEXT("카탈로그 %s -> %s"),
							OldValue.IsEmpty() ? TEXT("(빈값)") : *OldValue,
							Cell->IsEmpty() ? TEXT("(빈값)") : **Cell));
				}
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

				for (const FName& PropName : Map.TargetProperties)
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
					Inject.bTargetIsCatalogRow = false;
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
