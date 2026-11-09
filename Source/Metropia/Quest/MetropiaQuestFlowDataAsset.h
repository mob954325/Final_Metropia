/*
* [261105] 금액 분기별 완료 이벤트와 일반 이벤트 완료 대상을 플로우 에셋으로 통합
* @date 2026-11-05
* [261015] Cooking·Dungeon 퀘스트 순서와 보유 금액 분기 설정 추가
* [261015] 레벨 진입 시 무조건 재발급할 퀘스트 설정 추가
*/
// @date 2026-10-15
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetropiaQuestTypes.h"
#include "MetropiaQuestFlowDataAsset.generated.h"

// 지정 퀘스트 완료 시 보유 금액에 따라 다음 단계와 반복 대상을 선택한다.
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaQuestMoneyBranch
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName AfterQuestId;

	// 이 이벤트를 받으면 AfterQuestId의 활성 MANUAL 퀘스트를 완료한 뒤 금액을 판정한다.
	// 벽 교체 비용 차감 뒤 판정하려면 AdditionalGoalApplied를 지정한다.
	// 외부 완료는 DT의 기존 완료조건을 사용한다. 다른 완료 목록에 중복 등록하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EMetropiaQuestFlowEvent CompletionEvent = EMetropiaQuestFlowEvent::BusinessFinished;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
	int32 RequiredMoney = 1;

	// 목표 미달 시 같은 카테고리에서 다시 발급할 퀘스트
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName BelowMoneyQuestId;

	// 목표 이상 시 발급할 퀘스트. None이면 배열의 다음 항목으로 진행한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName AtLeastMoneyQuestId;

	// 목표 미달 시 다른 카테고리도 이 단계로 되돌린다. None이면 다른 카테고리는 유지한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName RepeatOtherCategoryFromQuestId;
};

/**
 * @brief 카테고리별 퀘스트 순서와 반복 분기 정의
 * @details ID는 퀘스트 DT의 행 이름이다. 배열 순서대로 진행하고 금액 분기가 있는 항목만 다음 ID를 재지정한다.
 */
UCLASS(BlueprintType)
class METROPIA_API UMetropiaQuestFlowDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flow")
	TArray<FName> CookingQuestIds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flow")
	TArray<FName> DungeonQuestIds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flow")
	TArray<FMetropiaQuestMoneyBranch> MoneyBranches;

	// 금액 분기가 없는 활성 MANUAL 퀘스트의 영업 종료 완료 대상이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flow|Completion Events")
	TArray<FName> BusinessFinishedQuestIds;

	// 금액 분기가 없는 활성 MANUAL 퀘스트의 탈출 종료 완료 대상이다. 성공·실패 모두 포함한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flow|Completion Events")
	TArray<FName> EscapeFinishedQuestIds;

	// 키 레벨(이름만, 경로·PIE 접두사 제외)에 진입하면 진행 상태와 관계없이 값 퀘스트를 다시 발급한다.
	// 같은 카테고리의 활성 퀘스트는 완료 대기 중이어도 제거하고, 배열 순서도 해당 퀘스트 위치로 맞춘다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Flow")
	TMap<FName, FName> LevelEntryQuestIds;
};
