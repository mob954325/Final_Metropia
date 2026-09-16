/*
* [260805] DT2Fragment 툴 Applier 신규 작성
*/

/**
 * @brief	Planner 가 만든 계획을 실행한다. 쓰기 전담.
 * @date	2026-08-05
 * @note	FScopedTransaction 은 저장 전 메모리 상태만 되돌린다. 파일 되돌리기는 SVN revert 뿐이다.
 */

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "DT2FragTypes.h"

class UBlueprint;
class UDataTable;
class UDT2FragToolParams;
class UInv_ItemComponent;

class FDT2FragApplier
{
public:
	static FDT2FragReport Execute(const FDT2FragPlan& Plan, const UDT2FragToolParams* Params);

private:
	/* @Briefs 리플렉션으로 문자열 셀을 구조체 필드에 주입한다.
	 * @Details 카탈로그 Row 와 Fragment 양쪽에서 같은 함수를 쓴다.
	 *          FText 만 로컬라이제이션 때문에 분기하고 나머지는 ImportText_Direct 에 맡긴다. */
	static bool InjectCell(void* Container, const UStruct* Struct, FName PropName,
	                       const FString& Cell, FString& OutError);

	// 계획된 RowName 에 대응하는 BP 를 새로 만든다.
	static UBlueprint* CreateItemBlueprint(const FString& AssetName, const UDT2FragToolParams* Params, FString& OutError);
};

#endif
