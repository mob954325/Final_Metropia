/*
* [261105] 게임 이벤트를 퀘스트 플로우에 전달하는 NotifyQuestFlowEvent 추가
* @date 2026-11-05
* [261023] SetQuestFinished의 적용 대상을 수동 완료 타입으로 안내
* [261001] 퀘스트 발급·달성 카운트 조작용 정적 함수 라이브러리 추가
* [261015] COUNT 전용 조작 안내 및 트리거 도달 알림 추가
* [261015] 상호작용 퀘스트 완료 여부를 설정하는 SetQuestFinished 추가
* [261015] UI·플로우 공용 현재 레벨 판별 및 플로우 서브시스템 조회 추가
* [261015] 몬스터 처치 통지 NotifyMonsterKilled 추가
* [261016] 퀘스트 FadeOut 연출 종료 통지 NotifyQuestFadeOutFinished 추가
*/
// @date 2026-10-01
// @date 2026-10-15
// @date 2026-10-23
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Metropia/Quest/MetropiaQuestTypes.h"
#include "MetropiaQuestFunctionLibrary.generated.h"

class UMetropiaQuestSubsystem;
class UMetropiaQuestFlowSubsystem;

/**
 * @brief 퀘스트 발급과 달성 카운트 조작 함수가 모여있는 클래스
 * @details MetropiaQuestSubsystem을 찾아서 함수를 호출한다. 어디서든 WorldContext만 있으면 호출할 수 있다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static UMetropiaQuestSubsystem* GetMetropiaQuestSubsystem(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest|Flow", meta=(WorldContext="WorldContextObject"))
	static UMetropiaQuestFlowSubsystem* GetMetropiaQuestFlowSubsystem(const UObject* WorldContextObject);

	// 현재 GameMode 종류로 Dungeon/Cooking을 판별한다. 다른 레벨 또는 초기화 전이면 거짓.
	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool TryGetCurrentQuestDisplayLevel(const UObject* WorldContextObject, EMetropiaQuestDisplayLevel& OutLevel);

	// 퀘스트를 발급한다. DT에 없거나 이미 진행 중이면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool IssueQuest(const UObject* WorldContextObject, FName QuestId);

	// 달성 카운트를 Amount만큼 더한다. 진행 중이 아니면 거짓.
	// [261015] COUNT 타입에만 적용하며 비COUNT도 거짓을 반환한다.
	// [261015] ITEM_COUNT·KILL_COUNT에 적용한다. 그 외 타입은 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool AddQuestProgress(const UObject* WorldContextObject, FName QuestId, int32 Amount = 1);

	// 달성 카운트를 직접 지정한다. 진행 중이 아니면 거짓.
	// [261015] COUNT 타입에만 적용하며 비COUNT도 거짓을 반환한다.
	// [261015] ITEM_COUNT·KILL_COUNT에 적용한다. 그 외 타입은 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool SetQuestProgress(const UObject* WorldContextObject, FName QuestId, int32 NewCount);

	// 퀘스트 UI의 FadeOut 연출이 끝났음을 알린다. 이 알림이 와야 플로우가 완료한 퀘스트를 제거한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static void NotifyQuestFadeOutFinished(const UObject* WorldContextObject, FName QuestId);

	// 처치한 몬스터의 태그를 전달한다. 갱신한 KILL_COUNT 퀘스트 개수를 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static int32 NotifyMonsterKilled(const UObject* WorldContextObject, FGameplayTag MonsterTag);

	// 활성 MANUAL(수동) 퀘스트를 완료(true)/미완료(false)로 설정한다. 반환값은 요청 처리 성공 여부다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool SetQuestFinished(const UObject* WorldContextObject, FName QuestId, bool bFinished);

	// 완료 대상과 소유금 분기는 DA_QuestFlow의 이벤트 설정으로 결정한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest|Flow", meta=(WorldContext="WorldContextObject"))
	static void NotifyQuestFlowEvent(const UObject* WorldContextObject, EMetropiaQuestFlowEvent Event);

	// 플레이어가 도달한 트리거 고유명을 전달한다. 새로 완료한 퀘스트 개수를 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static int32 NotifyQuestTriggerReached(const UObject* WorldContextObject, FName TriggerId);

	// 진행 목록에서 퀘스트를 제거한다. 진행 중이 아니면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool RemoveQuest(const UObject* WorldContextObject, FName QuestId);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool IsQuestActive(const UObject* WorldContextObject, FName QuestId);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool IsQuestCompleted(const UObject* WorldContextObject, FName QuestId);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool GetQuestProgress(const UObject* WorldContextObject, FName QuestId, int32& OutCurrentCount, int32& OutTargetCount);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool GetQuestRow(const UObject* WorldContextObject, FName QuestId, FMetropiaQuestTableRow& OutRow);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static TArray<FMetropiaActiveQuest> GetActiveQuests(const UObject* WorldContextObject);
};
