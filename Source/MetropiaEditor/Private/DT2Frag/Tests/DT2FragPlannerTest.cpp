/*
* [260915] DT2Frag 에디터 모듈 이동
*/
// @date 2026-09-15

/*
* [260914] 단순 카탈로그와 Fragment 전용 매핑 테스트로 전환
*/
// @date 2026-09-14

/*
* [260805] DT2Fragment 툴 Planner 테스트 신규 작성
*/

/**
 * @brief	FDT2FragPlanner::Analyze 검증. 카탈로그 필드 경로와 신규 생성 경로를 확인한다.
 * @date	2026-08-05
 * @note	Fragment 주입 경로는 BP 픽스처가 필요하므로 실데이터 관찰(Task 9)로 검증한다.
 */

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/Actor/Item/FMetropiaItemCatalog.h"
#include "DT2Frag/DT2FragCsvParser.h"
#include "DT2Frag/DT2FragMappingAsset.h"
#include "DT2Frag/DT2FragPlanner.h"
#include "DT2Frag/DT2FragToolParams.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDT2FragPlannerAnalyzeTest,
    "Metropia.DT2Frag.Planner.Analyze",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragPlannerAnalyzeTest::RunTest(const FString& Parameters)
{
    UDataTable* Catalog = NewObject<UDataTable>();
    Catalog->RowStruct = FMetropiaItemCatalog::StaticStruct();
    Catalog->AddRow(TEXT("wp_001"), FMetropiaItemCatalog());
    UDT2FragMappingAsset* Mapping = NewObject<UDT2FragMappingAsset>();
    UDT2FragToolParams* Params = NewObject<UDT2FragToolParams>();
    Params->Catalog = Catalog;
    Params->Mapping = Mapping;
    FDT2FragMapping& Map = Mapping->Mappings.AddDefaulted_GetRef();
    Map.SheetHeader = TEXT("이름");
    Map.FragmentStruct = FInv_TextFragment::StaticStruct();
    Map.FragmentTag = FGameplayTag::RequestGameplayTag(TEXT("FragmentTags.ItemNameFragment"));
    Map.TargetProperties.Add(TEXT("FragmentText"));
    FDT2FragSheet Sheet;
    Sheet.Headers = { TEXT("RowName"), TEXT("이름") };
    Sheet.Rows.Add({ { TEXT("RowName"), TEXT("wp_900") }, { TEXT("이름"), TEXT("검") } });
    const FDT2FragPlan Plan = FDT2FragPlanner::Analyze(Params, Sheet);
    TestFalse(TEXT("신규 생성 허용"), Plan.bBlocked);
    TestEqual(TEXT("생성, Row, 연결, Fragment 추가, 주입"), Plan.Actions.Num(), 5);
    int32 InjectCount = 0;
    for (const FDT2FragAction& Action : Plan.Actions)
    {
        if (Action.Type == EDT2FragActionType::InjectProperty)
        {
            ++InjectCount;
            TestTrue(TEXT("Fragment만 주입 대상"), Action.FragmentStruct == FInv_TextFragment::StaticStruct());
            TestEqual(TEXT("값 유지"), Action.NewValue, FString(TEXT("검")));
        }
    }
    TestEqual(TEXT("Fragment 주입 1건"), InjectCount, 1);
    Mapping->Mappings.Reset();
    Sheet.Rows.Reset();
    Sheet.Rows.Add({ { TEXT("RowName"), TEXT("wp_001") } });
    const FDT2FragPlan ExistingPlan = FDT2FragPlanner::Analyze(Params, Sheet);
    TestEqual(TEXT("기존 Row 재생성 및 일반 필드 쓰기 없음"), ExistingPlan.Actions.Num(), 0);
    TestEqual(TEXT("기존 연결 누락 보고"), ExistingPlan.Report.CountOf(EDT2FragGrade::LinkMissing), 1);
    TestEqual(TEXT("분석은 카탈로그 행을 추가하지 않음"), Catalog->GetRowMap().Num(), 1);
    return true;
}
#endif
