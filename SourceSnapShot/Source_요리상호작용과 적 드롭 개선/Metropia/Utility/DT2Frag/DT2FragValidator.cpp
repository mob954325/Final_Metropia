/*
* [260805] DT2Fragment 툴 매핑 검증기 신규 작성
*/

/**
 * @date	2026-08-05
 */

#include "DT2FragValidator.h"

#if WITH_EDITOR

#include "Engine/DataTable.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "DT2FragCsvParser.h"
#include "DT2FragLog.h"
#include "DT2FragMappingAsset.h"
#include "DT2FragTypes.h"

void FDT2FragValidator::ValidateMapping(const UDT2FragMappingAsset* Mapping,
                                        const UDataTable* Catalog,
                                        FDT2FragReport& InOut)
{
	if (!Mapping)
	{
		InOut.Add(EDT2FragGrade::Failed, NAME_None, TEXT("Mapping"), TEXT("매핑 에셋이 지정되지 않았다."));
		InOut.bAborted = true;
		return;
	}

	if (!Catalog || !Catalog->RowStruct)
	{
		InOut.Add(EDT2FragGrade::Failed, NAME_None, TEXT("Catalog"), TEXT("카탈로그 DataTable이 지정되지 않았다."));
		InOut.bAborted = true;
		return;
	}

	if (!Catalog->RowStruct->IsChildOf(FInv_ItemCatalogRow::StaticStruct()))
	{
		InOut.Add(EDT2FragGrade::Failed, NAME_None, TEXT("Catalog"),
			FString::Printf(TEXT("카탈로그의 RowStruct 가 FInv_ItemCatalogRow 파생이 아니다: %s"),
				*Catalog->RowStruct->GetName()));
		InOut.bAborted = true;
		return;
	}

	if (Mapping->RowNameHeader.IsEmpty())
	{
		InOut.Add(EDT2FragGrade::Failed, NAME_None, TEXT("RowNameHeader"), TEXT("RowName 으로 쓸 헤더가 비어 있다."));
		InOut.bAborted = true;
	}

	for (const FDT2FragMapping& Row : Mapping->Mappings)
	{
		const FString Label = Row.SheetHeader.IsEmpty() ? TEXT("(빈 헤더)") : Row.SheetHeader;

		if (Row.SheetHeader.IsEmpty())
		{
			InOut.Add(EDT2FragGrade::Failed, NAME_None, Label, TEXT("SheetHeader 가 비어 있다."));
			InOut.bAborted = true;
			continue;
		}

		const bool bHasCatalogTarget = !Row.CatalogField.IsNone();
		const bool bHasFragmentTarget = Row.FragmentStruct != nullptr;

		if (!bHasCatalogTarget && !bHasFragmentTarget)
		{
			InOut.Add(EDT2FragGrade::Failed, NAME_None, Label, TEXT("목적지가 없다. CatalogField 나 FragmentStruct 중 하나는 지정해야 한다."));
			InOut.bAborted = true;
			continue;
		}

		if (bHasCatalogTarget)
		{
			const FProperty* Prop = Catalog->RowStruct->FindPropertyByName(Row.CatalogField);
			if (!Prop)
			{
				InOut.Add(EDT2FragGrade::Failed, NAME_None, Label,
					FString::Printf(TEXT("카탈로그에 '%s' 필드가 없다."), *Row.CatalogField.ToString()));
				InOut.bAborted = true;
			}
			else if (Prop->HasAnyPropertyFlags(CPF_Transient))
			{
				InOut.Add(EDT2FragGrade::Failed, NAME_None, Label,
					FString::Printf(TEXT("'%s' 는 Transient 라 저장되지 않는다."), *Row.CatalogField.ToString()));
				InOut.bAborted = true;
			}
		}

		if (bHasFragmentTarget)
		{
			if (!Row.FragmentStruct->IsChildOf(FInv_ItemFragment::StaticStruct()))
			{
				InOut.Add(EDT2FragGrade::Failed, NAME_None, Label,
					FString::Printf(TEXT("FragmentStruct 가 FInv_ItemFragment 파생이 아니다: %s"),
						*Row.FragmentStruct->GetName()));
				InOut.bAborted = true;
			}

			if (!Row.FragmentTag.IsValid())
			{
				InOut.Add(EDT2FragGrade::Failed, NAME_None, Label,
					TEXT("FragmentStruct 를 지정하면 FragmentTag 도 지정해야 한다. 태그 없이 추가하면 조회가 전부 실패한다."));
				InOut.bAborted = true;
			}

			if (Row.TargetProperties.Num() == 0)
			{
				InOut.Add(EDT2FragGrade::Failed, NAME_None, Label, TEXT("TargetProperties 가 비어 있다."));
				InOut.bAborted = true;
			}

			for (const FName& PropName : Row.TargetProperties)
			{
				const FProperty* Prop = Row.FragmentStruct->FindPropertyByName(PropName);
				if (!Prop)
				{
					InOut.Add(EDT2FragGrade::Failed, NAME_None, Label,
						FString::Printf(TEXT("%s 에 '%s' 필드가 없다."),
							*Row.FragmentStruct->GetName(), *PropName.ToString()));
					InOut.bAborted = true;
				}
				else if (Prop->HasAnyPropertyFlags(CPF_Transient))
				{
					InOut.Add(EDT2FragGrade::Failed, NAME_None, Label,
						FString::Printf(TEXT("'%s' 는 Transient 라 저장되지 않는다."), *PropName.ToString()));
					InOut.bAborted = true;
				}
			}
		}
	}

	UE_LOG(LogMetropiaSheetTool, Log, TEXT("매핑 검증 완료. 실패 %d건"),
		InOut.CountOf(EDT2FragGrade::Failed));
}

void FDT2FragValidator::ValidateSheet(const UDT2FragMappingAsset* Mapping,
                                      const FDT2FragSheet& Sheet,
                                      FDT2FragReport& InOut)
{
	if (!Mapping)
	{
		InOut.Add(EDT2FragGrade::Failed, NAME_None, TEXT("Mapping"), TEXT("매핑 에셋이 지정되지 않았다."));
		InOut.bAborted = true;
		return;
	}

	TSet<FString> SheetHeaders(Sheet.Headers);

	if (!SheetHeaders.Contains(Mapping->RowNameHeader))
	{
		InOut.Add(EDT2FragGrade::Failed, NAME_None, Mapping->RowNameHeader,
			TEXT("RowName 헤더가 시트에 없다. 다른 시트를 불러온 것은 아닌지 확인한다."));
		InOut.bAborted = true;
	}

	TSet<FString> MappedHeaders;
	MappedHeaders.Add(Mapping->RowNameHeader);

	for (const FDT2FragMapping& Row : Mapping->Mappings)
	{
		MappedHeaders.Add(Row.SheetHeader);

		if (!SheetHeaders.Contains(Row.SheetHeader))
		{
			InOut.Add(EDT2FragGrade::Failed, NAME_None, Row.SheetHeader,
				TEXT("매핑이 요구하는 헤더가 시트에 없다. 다른 시트를 불러온 것은 아닌지 확인한다."));
			InOut.bAborted = true;
		}
	}

	for (const FString& Header : Sheet.Headers)
	{
		if (!MappedHeaders.Contains(Header))
		{
			InOut.Add(EDT2FragGrade::Unmapped, NAME_None, Header,
				TEXT("시트에 있으나 매핑되지 않아 무시된다."));
		}
	}
}

#endif
