/*
* [260915] DT2Frag 에디터 모듈 이동
*/
// @date 2026-09-15

/*
* [260914] 단순 카탈로그 및 고정 RowName 헤더 회귀 테스트
*/
// @date 2026-09-14

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "Metropia/Actor/Item/FMetropiaItemCatalog.h"
#include "DT2Frag/DT2FragCsvParser.h"
#include "DT2Frag/DT2FragMappingAsset.h"
#include "DT2Frag/DT2FragPlanner.h"
#include "DT2Frag/DT2FragToolParams.h"
#include "DT2Frag/DT2FragValidator.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDT2FragSimpleCatalogTest,
	"Metropia.DT2Frag.SimpleCatalog", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragSimpleCatalogTest::RunTest(const FString& Parameters)
{
	UDataTable* Catalog = NewObject<UDataTable>();
	Catalog->RowStruct = FMetropiaItemCatalog::StaticStruct();
	UDT2FragMappingAsset* Mapping = NewObject<UDT2FragMappingAsset>();
	UDT2FragToolParams* Params = NewObject<UDT2FragToolParams>();
	Params->Catalog = Catalog;
	Params->Mapping = Mapping;
	FDT2FragReport Report;
	FDT2FragValidator::ValidateMapping(Mapping, Catalog, Report);
	TestFalse(TEXT("단순 카탈로그 허용"), Report.bAborted);

	FDT2FragSheet Sheet;
	Sheet.Headers = { TEXT("RowName") };
	Sheet.Rows.Add({ { TEXT("RowName"), TEXT("wp_900") } });
	FDT2FragReport SheetReport;
	FDT2FragValidator::ValidateSheet(Mapping, Sheet, SheetReport);
	TestFalse(TEXT("별도 설정 없이 RowName 헤더 허용"), SheetReport.bAborted);
	const FDT2FragPlan Plan = FDT2FragPlanner::Analyze(Params, Sheet);
	TestFalse(TEXT("신규 생성 계획 허용"), Plan.bBlocked);
	TestEqual(TEXT("BP 생성, Row 추가, 클래스 연결만 계획"), Plan.Actions.Num(), 3);
	if (Plan.Actions.Num() == 3)
	{
		TestTrue(TEXT("BP 생성"), Plan.Actions[0].Type == EDT2FragActionType::CreateBlueprint);
		TestTrue(TEXT("Row 추가"), Plan.Actions[1].Type == EDT2FragActionType::AddRow);
		TestTrue(TEXT("BP 연결"), Plan.Actions[2].Type == EDT2FragActionType::LinkActorClass);
		TestEqual(TEXT("입력 ItemId 유지"), Plan.Actions[1].RowName, FName(TEXT("wp_900")));
	}
	TestEqual(TEXT("분석은 DT를 수정하지 않음"), Catalog->GetRowMap().Num(), 0);

	Sheet.Headers = { TEXT("Other"), TEXT("RowName") };
	FDT2FragReport WrongReport;
	FDT2FragValidator::ValidateSheet(Mapping, Sheet, WrongReport);
	TestTrue(TEXT("RowName이 첫 열이 아니면 차단"), WrongReport.bAborted);
	Sheet.Headers.Reset();
	FDT2FragReport EmptyReport;
	FDT2FragValidator::ValidateSheet(Mapping, Sheet, EmptyReport);
	TestTrue(TEXT("헤더가 없으면 차단"), EmptyReport.bAborted);
	return true;
}
#endif
