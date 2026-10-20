/*
* [260915] 빈 대상 변수 목록의 헤더 기본값 처리 및 실패 로그 추가
*/
// @date 2026-09-15

/*
* [260914] 단순 카탈로그 전환 및 스키마 불필요 설정 제거
*/
// @date 2026-09-14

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
#include "Metropia/Actor/Item/FMetropiaItemCatalog.h"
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

	if (!Catalog->RowStruct->IsChildOf(FMetropiaItemCatalog::StaticStruct()))
	{
		InOut.Add(EDT2FragGrade::Failed, NAME_None, TEXT("Catalog"),
			FString::Printf(TEXT("카탈로그의 RowStruct 가 FMetropiaItemCatalog 파생이 아니다: %s"),
				*Catalog->RowStruct->GetName()));
		InOut.bAborted = true;
		return;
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

		const bool bHasFragmentTarget = Row.FragmentStruct != nullptr;

		if (!bHasFragmentTarget)
		{
			InOut.Add(EDT2FragGrade::Failed, NAME_None, Label, TEXT("목적지가 없다. FragmentStruct 를 지정해야 한다."));
			InOut.bAborted = true;
			continue;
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

			for (const FName& PropName : Row.GetResolvedTargetProperties())
			{
				const FProperty* Prop = Row.FragmentStruct->FindPropertyByName(PropName);
				if (!Prop)
				{
					const FString Error = FString::Printf(TEXT("%s 에 '%s' 필드가 없다. SheetHeader: '%s'%s"),
						*Row.FragmentStruct->GetName(), *PropName.ToString(), *Row.SheetHeader,
						Row.TargetProperties.IsEmpty() ? TEXT(" (TargetProperties가 비어 있어 헤더명을 사용함)") : TEXT(""));
					InOut.Add(EDT2FragGrade::Failed, NAME_None, Label, Error);
					UE_LOG(LogMetropiaSheetTool, Error, TEXT("%s"), *Error);
					InOut.bAborted = true;
				}
				else if (Prop->HasAnyPropertyFlags(CPF_Transient))
				{
					const FString Error = FString::Printf(TEXT("%s의 '%s' 는 Transient 라 저장되지 않는다. SheetHeader: '%s'"),
						*Row.FragmentStruct->GetName(), *PropName.ToString(), *Row.SheetHeader);
					InOut.Add(EDT2FragGrade::Failed, NAME_None, Label, Error);
					UE_LOG(LogMetropiaSheetTool, Error, TEXT("%s"), *Error);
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

	if (Sheet.Headers.IsEmpty() || Sheet.Headers[0] != TEXT("RowName"))
	{
		InOut.Add(EDT2FragGrade::Failed, NAME_None, TEXT("RowName"),
			TEXT("CSV 첫 번째 헤더는 RowName 이어야 한다."));
		InOut.bAborted = true;
	}

	TSet<FString> MappedHeaders;
	MappedHeaders.Add(TEXT("RowName"));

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
