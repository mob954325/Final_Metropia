/*
* [260915] DT2Frag 에디터 모듈 이동
*/
// @date 2026-09-15

/*
* [260914] 단순 카탈로그와 Fragment 전용 매핑 테스트로 전환
*/
// @date 2026-09-14

/*
* [260805] DT2Fragment 툴 검증기 테스트 신규 작성
*/

/**
 * @brief	FDT2FragValidator 검증
 * @date	2026-08-05
 */

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "Metropia/Actor/Item/FMetropiaItemCatalog.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "DT2Frag/DT2FragCsvParser.h"
#include "DT2Frag/DT2FragMappingAsset.h"
#include "DT2Frag/DT2FragTypes.h"
#include "DT2Frag/DT2FragValidator.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDT2FragValidatorMappingTest,
	"Metropia.DT2Frag.Validator.Mapping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragValidatorMappingTest::RunTest(const FString& Parameters)
{
	UDataTable* Catalog = NewObject<UDataTable>();
	Catalog->RowStruct = FMetropiaItemCatalog::StaticStruct();
	Catalog->AddToRoot();

	UDT2FragMappingAsset* Mapping = NewObject<UDT2FragMappingAsset>();
	Mapping->AddToRoot();

	// [260805] 정상 행: 카탈로그 필드만 노린다.
	// [260914] Fragment의 문자열 필드로 검증한다.
	FDT2FragMapping& Good = Mapping->Mappings.AddDefaulted_GetRef();
	Good.SheetHeader = TEXT("공격력");
	Good.FragmentStruct = FInv_TextFragment::StaticStruct();
	Good.FragmentTag = FGameplayTag::RequestGameplayTag(TEXT("FragmentTags.ItemNameFragment"));
	Good.TargetProperties.Add(TEXT("FragmentText"));

	// 오타 행: 카탈로그에 없는 필드명.
	FDT2FragMapping& Typo = Mapping->Mappings.AddDefaulted_GetRef();
	Typo.SheetHeader = TEXT("내구도");
	Typo.FragmentStruct = FInv_TextFragment::StaticStruct();
	Typo.FragmentTag = FGameplayTag::RequestGameplayTag(TEXT("FragmentTags.ItemNameFragment"));
	Typo.TargetProperties.Add(TEXT("DurabilityTypo"));

	// 태그 누락 행: FragmentStruct 를 지정했는데 FragmentTag 가 비었다.
	FDT2FragMapping& NoTag = Mapping->Mappings.AddDefaulted_GetRef();
	NoTag.SheetHeader = TEXT("이름");
	NoTag.FragmentStruct = FInv_TextFragment::StaticStruct();
	NoTag.TargetProperties.Add(TEXT("FragmentText"));

	// 목적지 없는 행.
	FDT2FragMapping& NoTarget = Mapping->Mappings.AddDefaulted_GetRef();
	NoTarget.SheetHeader = TEXT("비고");

	FDT2FragReport Report;
	FDT2FragValidator::ValidateMapping(Mapping, Catalog, Report);

	TestTrue(TEXT("게이트 중단 표시"), Report.bAborted);
	TestEqual(TEXT("실패 3건 (오타 / 태그누락 / 목적지없음)"),
		Report.CountOf(EDT2FragGrade::Failed), 3);

	Mapping->RemoveFromRoot();
	Catalog->RemoveFromRoot();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDT2FragValidatorSheetTest,
	"Metropia.DT2Frag.Validator.Sheet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragValidatorSheetTest::RunTest(const FString& Parameters)
{
	UDT2FragMappingAsset* Mapping = NewObject<UDT2FragMappingAsset>();
	Mapping->AddToRoot();

	FDT2FragMapping& Row = Mapping->Mappings.AddDefaulted_GetRef();
	Row.SheetHeader = TEXT("공격력");

	// 시트에 "공격력" 이 없다 -> 헤더 지문 실패.
	FDT2FragSheet Wrong;
	Wrong.Headers = { TEXT("RowName"), TEXT("맛") };
	Wrong.Rows.AddDefaulted();

	FDT2FragReport WrongReport;
	FDT2FragValidator::ValidateSheet(Mapping, Wrong, WrongReport);
	TestTrue(TEXT("지문 불일치는 중단"), WrongReport.bAborted);

	// 시트에 "비고" 가 더 있다 -> 통과하되 Unmapped 1건.
	FDT2FragSheet Right;
	Right.Headers = { TEXT("RowName"), TEXT("공격력"), TEXT("비고") };
	Right.Rows.AddDefaulted();

	FDT2FragReport RightReport;
	FDT2FragValidator::ValidateSheet(Mapping, Right, RightReport);
	TestFalse(TEXT("여분 헤더는 통과"), RightReport.bAborted);
	TestEqual(TEXT("미매핑 컬럼 1건"),
		RightReport.CountOf(EDT2FragGrade::Unmapped), 1);

	Mapping->RemoveFromRoot();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDT2FragValidatorNullInputTest,
	"Metropia.DT2Frag.Validator.NullInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragValidatorNullInputTest::RunTest(const FString& Parameters)
{
	UDataTable* Catalog = NewObject<UDataTable>();
	Catalog->RowStruct = FMetropiaItemCatalog::StaticStruct();
	Catalog->AddToRoot();

	UDT2FragMappingAsset* Mapping = NewObject<UDT2FragMappingAsset>();
	Mapping->AddToRoot();

	// 매핑 에셋이 없는 경우
	{
		FDT2FragReport Report;
		FDT2FragValidator::ValidateMapping(nullptr, Catalog, Report);
		TestTrue(TEXT("ValidateMapping: Mapping null 이면 중단"), Report.bAborted);
		TestTrue(TEXT("ValidateMapping: Mapping null 이면 사유가 남는다"),
			Report.CountOf(EDT2FragGrade::Failed) >= 1);
	}

	// 카탈로그가 없는 경우
	{
		FDT2FragReport Report;
		FDT2FragValidator::ValidateMapping(Mapping, nullptr, Report);
		TestTrue(TEXT("ValidateMapping: Catalog null 이면 중단"), Report.bAborted);
		TestTrue(TEXT("ValidateMapping: Catalog null 이면 사유가 남는다"),
			Report.CountOf(EDT2FragGrade::Failed) >= 1);
	}

	// ValidateSheet 에 매핑 에셋이 없는 경우 — 이번 수정 대상
	{
		FDT2FragSheet Sheet;
		Sheet.Headers = { TEXT("RowName") };
		Sheet.Rows.AddDefaulted();

		FDT2FragReport Report;
		FDT2FragValidator::ValidateSheet(nullptr, Sheet, Report);
		TestTrue(TEXT("ValidateSheet: Mapping null 이면 중단"), Report.bAborted);
		TestTrue(TEXT("ValidateSheet: Mapping null 이면 사유가 남는다"),
			Report.CountOf(EDT2FragGrade::Failed) >= 1);
	}

	Mapping->RemoveFromRoot();
	Catalog->RemoveFromRoot();
	return true;
}

#endif
