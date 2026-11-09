/*
* [261106] 벽 교체 비용 차감 후 알리는 플로우 이벤트 AdditionalGoalApplied 추가
* @date 2026-11-06
* [261105] 플로우에서 처리할 영업 종료·탈출 종료 이벤트 구분 추가
* @date 2026-11-05
* [261028] 완료조건과 독립적인 소지금 표시 및 목표 금액 설정 추가
* [261023] 수동 완료타입 및 상호작용 대상 InteractionId 추가
* [261001] 퀘스트 DataTable 행 구조체와 진행 중 퀘스트 구조체 추가
* [261006] 퀘스트 DataTable 행에 퀘스트 제목(Title) 추가
* [261013] 퀘스트 설명과 별도로 목표 표시 문구(ObjectiveText) 추가
* [261015] 완료조건 타입·대상 추가 및 TargetCount를 Count로 통합
* [261015] 외부에서 완료 여부를 설정하는 상호작용 타입 추가
* [261015] 퀘스트 UI 표시 레벨(Dungeon/Cooking) 설정 추가
* [261015] 플로우의 완료 유지 중 상태 변경 방지용 잠금 추가
* [261015] COUNT를 아이템 보유(ITEM_COUNT)·몬스터 처치(KILL_COUNT)로 분리하고 대상 태그 추가
*/
// @date 2026-10-01
// @date 2026-10-06
// @date 2026-10-13
// @date 2026-10-15
// @date 2026-10-23
// @date 2026-10-28
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "MetropiaQuestTypes.generated.h"

// 퀘스트를 UI에 표시할 레벨 종류. 완료조건의 목적지 레벨과는 별도 설정이다.
UENUM(BlueprintType)
enum class EMetropiaQuestDisplayLevel : uint8
{
	Dungeon UMETA(DisplayName="Dungeon"),
	Cooking UMETA(DisplayName="Cooking")
};

// 게임에서는 이벤트만 통지하고 완료 대상은 QuestFlow에서 선택한다.
UENUM(BlueprintType)
enum class EMetropiaQuestFlowEvent : uint8
{
	None UMETA(DisplayName="외부 완료"),
	BusinessFinished UMETA(DisplayName="영업 종료"),
	EscapeFinished UMETA(DisplayName="탈출 종료"),
	AdditionalGoalApplied UMETA(DisplayName="벽 교체 비용 차감")
};

// 퀘스트 완료조건
// [261015] COUNT를 ITEM_COUNT·KILL_COUNT로 분리했다. 기존 COUNT 값은 CoreRedirects로 ITEM_COUNT가 된다.
UENUM(BlueprintType)
enum class EMetropiaQuestCompleteType : uint8
{
	ITEM_COUNT UMETA(DisplayName="아이템 보유"),
	KILL_COUNT UMETA(DisplayName="몬스터 처치"),
	REACH_POSITION UMETA(DisplayName="트리거 도달"),
	SCENE_CHANGE UMETA(DisplayName="레벨 전환"),
	INTERACT UMETA(DisplayName="상호작용"),
	MANUAL UMETA(DisplayName="수동")
};

/**
 * @brief 퀘스트 정의 DataTable의 행
 * @details 행 이름(Row Name)이 곧 퀘스트 ID다.
 */
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaQuestTableRow : public FTableRowBase
{
	GENERATED_BODY()

	// 퀘스트 제목
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Title;

	// 퀘스트 내용
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Description;

	// 퀘스트 목표 표시 문구
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Objective;

	// 완료조건과 관계없이 목표 문구 뒤에 현재 소지금과 목표 금액을 표시한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display")
	bool bMoneyView = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display", meta=(ClampMin="0", EditCondition="bMoneyView", EditConditionHides))
	int32 TargetMoney = 0;

	// 퀘스트를 UI 목록에 표시할 레벨 종류
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display")
	EMetropiaQuestDisplayLevel DisplayLevel = EMetropiaQuestDisplayLevel::Dungeon;

	// 퀘스트 완료조건
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Completion")
	EMetropiaQuestCompleteType CompleteType = EMetropiaQuestCompleteType::ITEM_COUNT;

	// 퀘스트 완료에 필요한 달성 카운트
	// [261015] ITEM_COUNT·KILL_COUNT 공용 목표 수량이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Completion", meta=(ClampMin="1", EditCondition="CompleteType == EMetropiaQuestCompleteType::ITEM_COUNT || CompleteType == EMetropiaQuestCompleteType::KILL_COUNT", EditConditionHides))
	int32 Count = 1;

	// 보유 수량을 합산할 아이템 종류(ItemType). 계층 일치로 비교하며, 비어 있으면 인벤토리의 모든 아이템을 합산한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Completion", meta=(Categories="GameItems", EditCondition="CompleteType == EMetropiaQuestCompleteType::ITEM_COUNT", EditConditionHides))
	FGameplayTagContainer TargetItemTags;

	// 처치 대상 몬스터 태그. 계층 일치로 비교하며, 비어 있으면 플레이어가 처치한 모든 몬스터를 센다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Completion", meta=(Categories="Monster", EditCondition="CompleteType == EMetropiaQuestCompleteType::KILL_COUNT", EditConditionHides))
	FGameplayTag TargetMonsterTag;

	// 도달을 알리는 트리거 액터에 별도로 설정한 고유명
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Completion", meta=(EditCondition="CompleteType == EMetropiaQuestCompleteType::REACH_POSITION", EditConditionHides))
	FName TargetTriggerId;

	// QuestInteractionComponent에 설정한 상호작용 대상의 ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Completion", meta=(EditCondition="CompleteType == EMetropiaQuestCompleteType::INTERACT", EditConditionHides))
	FName InteractionId = NAME_None;

	// 전환 목적지 레벨의 이름. 에셋 경로와 PIE 접두사는 입력하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Completion", meta=(EditCondition="CompleteType == EMetropiaQuestCompleteType::SCENE_CHANGE", EditConditionHides))
	FName TargetLevelName;
};

/**
 * @brief 현재 진행 중인 퀘스트 한 건의 ID와 달성 카운트
 */
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaActiveQuest
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FName QuestId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 CurrentCount = 0;

	// 플로우가 완료 후 제거를 기다리는 동안에는 진행값과 완료 상태를 고정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bCompletionLocked = false;
};
