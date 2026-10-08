/*
* [260805] DT2Fragment 툴 Planner 신규 작성
*/

/**
 * @brief	시트와 카탈로그를 대조해 적용 계획을 만든다. 읽기만 한다.
 * @date	2026-08-05
 * @note	이 클래스의 cpp 는 쓰기 API 를 include 하지 않는다.
 *			KismetEditorUtilities / DataTableEditorUtils / SourceControlHelpers / SavePackage 금지.
 *			"Load 는 파일을 쓰지 않는다" 를 규율이 아니라 구조로 보장하기 위해서다.
 */

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "DT2FragTypes.h"

struct FDT2FragSheet;
class UDataTable;
class UDT2FragToolParams;
class UInv_ItemComponent;

class FDT2FragPlanner
{
public:
	static FDT2FragPlan Analyze(const UDT2FragToolParams* Params, const FDT2FragSheet& Sheet);

	/* @Briefs Row 의 ItemActorClass 로 CDO 의 ItemComponent 를 찾는다.
	 * @Details 읽기 전용이라 여기 둔다. Applier 도 이 함수를 쓴다. */
	static UInv_ItemComponent* FindItemComponent(const UDataTable* Catalog, FName RowName);

private:
	// 시트 셀이 해당 타입의 기본값인지 판정한다. bSkipWhenSourceIsDefault 가 쓴다.
	static bool IsDefaultCell(const FString& Cell);

	// RowName 에서 생성할 BP 에셋 이름을 만든다. wp_002 -> BP_WP_002
	static FString MakeBlueprintName(FName RowName);

	// 현재 값을 문자열로 뽑는다. 리포트 표시 전용이다.
	static bool ExportCurrentValue(const void* Container, const UStruct* Struct,
	                               FName PropName, FString& Out);

	/* @Briefs 시트 셀이 현재 값과 같은지 판정한다.
	 * @Details 문자열 비교는 쓸 수 없다. float 0 을 ExportText 하면 "0.000000" 인데 시트에는 "0" 이 들어 있다.
	 *          셀을 임시 버퍼에 임포트해 FProperty::Identical 로 비교한다. */
	static bool IsSameAsCurrent(const void* Container, const UStruct* Struct,
	                            FName PropName, const FString& Cell);
};

#endif
