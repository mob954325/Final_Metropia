/*
* [260805] DT2Fragment 툴 Planner 테스트 신규 작성
*/

/**
 * @brief	FDT2FragPlanner::Analyze 검증. 카탈로그 필드 경로와 신규 생성 경로를 확인한다.
 * @date	2026-08-05
 * @note	Fragment 주입 경로는 BP 픽스처가 필요하므로 실데이터 관찰(Task 9)로 검증한다.
 */

#include "CoreMinimal.h"
#include "DataTableEditorUtils.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "Metropia/Utility/DT2Frag/DT2FragCsvParser.h"
#include "Metropia/Utility/DT2Frag/DT2FragMappingAsset.h"
#include "Metropia/Utility/DT2Frag/DT2FragPlanner.h"
#include "Metropia/Utility/DT2Frag/DT2FragToolParams.h"
#include "Metropia/Utility/DT2Frag/DT2FragTypes.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDT2FragPlannerAnalyzeTest,
	"Metropia.DT2Frag.Planner.Analyze",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragPlannerAnalyzeTest::RunTest(const FString& Parameters)
{
	UDataTable* Catalog = NewObject<UDataTable>();
	Catalog->RowStruct = FInv_ItemCatalogRow::StaticStruct();
	Catalog->AddToRoot();
	FDataTableEditorUtils::AddRow(Catalog, TEXT("wp_001"));
	FDataTableEditorUtils::AddRow(Catalog, TEXT("wp_002"));

	UDT2FragMappingAsset* Mapping = NewObject<UDT2FragMappingAsset>();
	Mapping->AddToRoot();
	Mapping->SheetName = TEXT("무기 시트");
	Mapping->RowNameHeader = TEXT("아이디");

	FDT2FragMapping& AttackRow = Mapping->Mappings.AddDefaulted_GetRef();
	AttackRow.SheetHeader = TEXT("공격력");
	AttackRow.CatalogField = TEXT("AttackPower");

	UDT2FragToolParams* Params = NewObject<UDT2FragToolParams>();
	Params->AddToRoot();
	// TSoftObjectPtr 은 생포인터에서 암시 변환된다.
	Params->Mapping = Mapping;
	Params->Catalog = Catalog;

	// wp_001 : 카탈로그에 있고 값이 달라진다 (기본값 0 -> 12)
	// wp_002 : 카탈로그에 있고 값이 같다 (기본값 0 -> 0). 액션이 생기면 안 된다.
	// wp_999 : 카탈로그에 없다. BP 와 Row 를 만들어야 한다.
	FDT2FragSheet Sheet;
	Sheet.Headers = { TEXT("아이디"), TEXT("공격력") };
	Sheet.Rows.Add({ { TEXT("아이디"), TEXT("wp_001") }, { TEXT("공격력"), TEXT("12") } });
	Sheet.Rows.Add({ { TEXT("아이디"), TEXT("wp_002") }, { TEXT("공격력"), TEXT("0") } });
	Sheet.Rows.Add({ { TEXT("아이디"), TEXT("wp_999") }, { TEXT("공격력"), TEXT("30") } });

	const FDT2FragPlan Plan = FDT2FragPlanner::Analyze(Params, Sheet);

	TestFalse(TEXT("차단되지 않음"), Plan.bBlocked);

	int32 CreateCount = 0;
	int32 AddRowCount = 0;
	int32 InjectAttackPower = 0;
	int32 InjectSourceSheet = 0;

	for (const FDT2FragAction& Action : Plan.Actions)
	{
		switch (Action.Type)
		{
		case EDT2FragActionType::CreateBlueprint: ++CreateCount; break;
		case EDT2FragActionType::AddRow:          ++AddRowCount; break;
		case EDT2FragActionType::InjectProperty:
			if (Action.PropertyName == TEXT("AttackPower")) { ++InjectAttackPower; }
			if (Action.PropertyName == TEXT("SourceSheet")) { ++InjectSourceSheet; }
			break;
		default: break;
		}
	}

	TestEqual(TEXT("없는 행 1개에 대해 BP 생성 액션"), CreateCount, 1);
	TestEqual(TEXT("없는 행 1개에 대해 Row 추가 액션"), AddRowCount, 1);

	// wp_001 은 값이 달라져 액션이 생기고, wp_002 는 같아서 안 생기고, wp_999 는 비교 대상이 없어 생긴다.
	TestEqual(TEXT("AttackPower 주입 2건 (변화 없는 wp_002 제외)"), InjectAttackPower, 2);
	TestEqual(TEXT("SourceSheet 주입 3건 (전 행)"), InjectSourceSheet, 3);
	TestTrue(TEXT("변화 없음 스킵이 리포트에 남는다"),
		Plan.Report.CountOf(EDT2FragGrade::Skipped) >= 1);

	Params->RemoveFromRoot();
	Mapping->RemoveFromRoot();
	Catalog->RemoveFromRoot();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDT2FragPlannerNewRowDataTypeFilterTest,
	"Metropia.DT2Frag.Planner.NewRowDataTypeFilter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragPlannerNewRowDataTypeFilterTest::RunTest(const FString& Parameters)
{
	UDataTable* Catalog = NewObject<UDataTable>();
	Catalog->RowStruct = FInv_ItemCatalogRow::StaticStruct();
	Catalog->AddToRoot();

	UDT2FragMappingAsset* Mapping = NewObject<UDT2FragMappingAsset>();
	Mapping->AddToRoot();
	Mapping->SheetName = TEXT("무기 시트");
	Mapping->RowNameHeader = TEXT("아이디");

	// DataType 컬럼을 매핑해둔다. 신규 행의 DataType 해석 근거가 된다.
	FDT2FragMapping& TypeRow = Mapping->Mappings.AddDefaulted_GetRef();
	TypeRow.SheetHeader = TEXT("타입");
	TypeRow.CatalogField = TEXT("DataType");

	// equip_wp 만 대상으로 하는 필터 매핑
	FDT2FragMapping& AttackRow = Mapping->Mappings.AddDefaulted_GetRef();
	AttackRow.SheetHeader = TEXT("공격력");
	AttackRow.CatalogField = TEXT("AttackPower");
	AttackRow.DataTypeFilter.Add(TEXT("equip_wp"));

	UDT2FragToolParams* Params = NewObject<UDT2FragToolParams>();
	Params->AddToRoot();
	Params->Mapping = Mapping;
	Params->Catalog = Catalog;

	// 카탈로그에 없는 신규 행. 시트가 DataType = equip_wp 라고 알려준다.
	FDT2FragSheet Sheet;
	Sheet.Headers = { TEXT("아이디"), TEXT("타입"), TEXT("공격력") };
	Sheet.Rows.Add({ { TEXT("아이디"), TEXT("wp_900") },
	                 { TEXT("타입"),   TEXT("equip_wp") },
	                 { TEXT("공격력"), TEXT("42") } });

	const FDT2FragPlan Plan = FDT2FragPlanner::Analyze(Params, Sheet);

	int32 InjectAttackPower = 0;
	for (const FDT2FragAction& Action : Plan.Actions)
	{
		if (Action.Type == EDT2FragActionType::InjectProperty &&
			Action.PropertyName == TEXT("AttackPower"))
		{
			++InjectAttackPower;
		}
	}

	// 필터가 시트의 DataType 으로 판정되므로 신규 행도 주입 대상이어야 한다.
	TestEqual(TEXT("신규 행도 DataTypeFilter 를 통과해 AttackPower 가 주입된다"),
		InjectAttackPower, 1);

	Params->RemoveFromRoot();
	Mapping->RemoveFromRoot();
	Catalog->RemoveFromRoot();
	return true;
}

#endif
