/*
* [261105] 상호작용 시작 시 활성 목록을 기준으로 성공한 대상 ID의 INTERACT 퀘스트 완료
* @date 2026-11-05
* [261103] 진행 중인 퀘스트를 모두 비우는 ResetQuestProgress 추가
* [261023] 수동 완료 타입으로 외부 완료 API 적용 대상 변경
* [261001] 퀘스트 발급·달성 카운트 관리 서브시스템 추가
* [261006] 퀘스트 목록·카운트 변경 알림 델리게이트(OnQuestUpdated) 추가
* [261006] 퀘스트 발급 실패 시 PrintStringWithClass로 사유 출력
* [261015] COUNT·트리거 도달·레벨 전환 완료조건 처리
* [261015] 상호작용 퀘스트 발급·완료 조회 및 SetQuestFinished 추가
* [261015] 카테고리당 한 건 발급 및 플로우 완료 잠금·내부 제거 지원
* [261015] 몬스터 처치 통지와 플레이어 인벤토리 보유 수량 기반 아이템 퀘스트 갱신 추가
* [261016] 제거 전 FadeOut 연출 시작·종료 알림(OnQuestFadeOutStarted/Finished) 추가
*/
// @date 2026-10-01
// @date 2026-10-06
// @date 2026-10-15
// @date 2026-10-23
// @date 2026-11-03
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaQuestTypes.h"
#include "MetropiaQuestSubsystem.generated.h"

class UDataTable;
class UMetropiaQuestProgressDataAsset;
class UMetropiaQuestFlowSubsystem;
class UInv_InventoryComponent;
class UInv_InventoryItem;
class UWorld;
struct FWorldContext;

// 퀘스트 발급, 제거, 달성 카운트가 실제로 바뀐 직후에 호출된다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMetropiaQuestUpdated);

// 퀘스트 제거 직전의 FadeOut 연출 시작·종료를 알린다. 퀘스트 ID를 함께 전달한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetropiaQuestFadeOut, FName, QuestId);

/**
 * @brief 퀘스트 발급과 달성 카운트를 관리하는 게임 인스턴스 서브시스템
 * @details 퀘스트 정의(ID, 내용, 목표 카운트)는 DataTable에서 읽고,
 *			진행 중인 퀘스트와 달성 카운트는 ProgressDataAsset에 기록한다.
 *			두 에셋은 ProjectSettings의 MetropiaQuestSettings에서 지정한다.
 *			목표 카운트에 도달한 퀘스트도 RemoveQuest를 호출하기 전까지 진행 목록에 남는다.
 *			블루프린트에서는 MetropiaQuestFunctionLibrary의 정적 함수로 호출한다.
 *			UI 등은 OnQuestUpdated에 바인딩해 변경이 있을 때만 갱신한다. (Tick으로 폴링하지 않는다)
 * @authors 강성근
 */
UCLASS()
class METROPIA_API UMetropiaQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// 진행 중인 퀘스트 목록이나 달성 카운트가 바뀌면 브로드캐스트한다.
	UPROPERTY(BlueprintAssignable, Category="Metropia|Quest")
	FOnMetropiaQuestUpdated OnQuestUpdated;

	// 플로우가 퀘스트를 제거하기 직전에 보낸다. 퀘스트 UI는 이때 FadeOut을 재생하고 끝나면 NotifyQuestFadeOutFinished를 호출한다.
	UPROPERTY(BlueprintAssignable, Category="Metropia|Quest")
	FOnMetropiaQuestFadeOut OnQuestFadeOutStarted;

	// UI의 FadeOut 연출이 끝났을 때 보낸다. 플로우가 이 알림을 받아 퀘스트를 제거한다.
	UPROPERTY(BlueprintAssignable, Category="Metropia|Quest")
	FOnMetropiaQuestFadeOut OnQuestFadeOutFinished;

	// FadeOut 연출 시작을 알린다. 구독한 UI가 없어도 호출할 수 있으며, 종료 알림이 없으면 플로우의 제한 시간에 제거된다.
	void NotifyQuestFadeOutStarted(FName QuestId);

	// FadeOut 연출 종료를 알린다. 해당 퀘스트가 FadeOut 중이 아니면 플로우가 무시한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	void NotifyQuestFadeOutFinished(FName QuestId);

	// DT에 있는 퀘스트를 진행 목록에 추가한다. DT에 없거나 이미 진행 중이면 거짓.
	// 실패하면 사유(세팅 미지정, 이미 진행 중, DT에 없음)를 PrintStringWithClass로 화면과 로그에 출력한다.
	// [261015] 같은 DisplayLevel에 활성 퀘스트가 있으면 추가 발급하지 않는다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool IssueQuest(FName QuestId);

	// 달성 카운트를 Amount만큼 더한다. 결과는 0 ~ TargetCount로 제한되며 음수도 허용한다. 진행 중이 아니면 거짓.
	// [261015] ITEM_COUNT·KILL_COUNT에만 적용한다. ITEM_COUNT는 다음 인벤토리 변경 때 보유 수량으로 다시 계산된다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool AddQuestProgress(FName QuestId, int32 Amount = 1);

	// 달성 카운트를 직접 지정한다. 결과는 0 ~ TargetCount로 제한된다. 진행 중이 아니면 거짓.
	// [261015] ITEM_COUNT·KILL_COUNT에만 적용한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool SetQuestProgress(FName QuestId, int32 NewCount);

	// 처치한 몬스터 태그와 계층 일치하는(대상이 비었으면 모든) 활성 KILL_COUNT를 1 올린다. 갱신한 퀘스트 개수를 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	int32 NotifyMonsterKilled(FGameplayTag MonsterTag);

	// ITEM_COUNT 보유 수량을 셀 플레이어 인벤토리를 지정한다. 변경 이벤트를 구독하고 즉시 다시 계산한다.
	void SetItemCountInventory(UInv_InventoryComponent* Inventory);

	// 활성 MANUAL(수동) 퀘스트를 완료(true)/미완료(false)로 설정한다. 반환값은 요청 처리 성공 여부다.
	// 같은 값을 다시 설정해도 참을 반환하며, 실제 상태가 바뀔 때만 갱신 알림을 보낸다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool SetQuestFinished(FName QuestId, bool bFinished);

	// 트리거 고유명이 일치하는 활성 도달 퀘스트를 완료하고, 새로 완료한 개수를 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	int32 NotifyQuestTriggerReached(FName TriggerId);

	// 성공한 상호작용의 ID와 실행 직전 활성 목록을 전달한다. 실행 중 새로 발급된 퀘스트에는 소급하지 않는다.
	int32 NotifyQuestInteractionSucceeded(FName InteractionId, const TArray<FMetropiaActiveQuest>& EligibleQuests);

	// 진행 목록에서 퀘스트를 제거한다. 진행 중이 아니면 거짓.
	// [261015] 완료 후 3초 대기 중에는 플로우 서브시스템만 제거할 수 있다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool RemoveQuest(FName QuestId);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	bool IsQuestActive(FName QuestId) const;

	// 진행 중이며 달성 카운트가 목표 카운트에 도달했으면 참
	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	bool IsQuestCompleted(FName QuestId) const;

	// 진행 중인 퀘스트의 현재/목표 카운트를 반환한다. 진행 중이 아니면 거짓.
	// 목표 출력은 COUNT의 Count 또는 도달·전환의 1이다. 기존 BP 출력 핀 이름은 유지한다.
	// [261015] INTERACT의 목표 출력도 1이다.
	// [261023] MANUAL의 목표 출력도 1이다.
	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	bool GetQuestProgress(FName QuestId, int32& OutCurrentCount, int32& OutTargetCount) const;

	// DT에서 퀘스트 정의(내용, 목표 카운트)를 가져온다. 없으면 거짓.
	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	bool GetQuestRow(FName QuestId, FMetropiaQuestTableRow& OutRow) const;

	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	TArray<FMetropiaActiveQuest> GetActiveQuests() const;

	// [261103] 진행 중인 퀘스트를 완료 잠금과 관계없이 모두 제거한다. 새 게임 시작 시 사용하며, 제거된 항목이 있으면 갱신 알림을 보낸다.
	void ResetQuestProgress();

private:
	friend class UMetropiaQuestFlowSubsystem;

	bool LockQuestCompletion(FName QuestId);
	bool RemoveQuestInternal(FName QuestId, bool bAllowLocked);

	const FMetropiaQuestTableRow* FindQuestRow(FName QuestId) const;
	FMetropiaActiveQuest* FindActiveQuest(FName QuestId);
	const FMetropiaActiveQuest* FindActiveQuest(FName QuestId) const;

	// 조건별 유효 목표값. COUNT는 Count, 도달·전환은 1이다.
	// [261015] 외부에서 완료 여부를 설정하는 INTERACT도 1을 사용한다.
	// [261023] 외부 완료 설정은 MANUAL로 분리했으며 목표값은 1이다.
	// [261015] ITEM_COUNT·KILL_COUNT는 Count를 사용한다.
	int32 GetRequiredCount(const FMetropiaQuestTableRow& Row) const;

	// 달성 카운트를 0 ~ TargetCount로 제한해 기록한다.
	// [261015] COUNT 전용으로 Count까지 제한한다. 더하기는 int64로 계산해 오버플로를 방지한다.
	// [261015] ITEM_COUNT·KILL_COUNT에 적용한다.
	bool ApplyQuestCount(FName QuestId, int64 NewCount);

	// 지정 인벤토리에서 ItemType이 태그 중 하나와 계층 일치하는 아이템 수량을 합산한다. 태그가 비면 전체를 합산한다.
	int32 CountOwnedItems(const FGameplayTagContainer& ItemTags) const;

	// 활성 ITEM_COUNT의 진행값을 현재 보유 수량으로 맞춘다. 완료 잠금 중인 항목은 고정한다.
	void RefreshItemCountQuests();

	UFUNCTION()
	void HandleInventoryItemChanged(UInv_InventoryItem* Item);

	// ITEM_COUNT 보유 수량을 세는 플레이어 인벤토리. 레벨 전환으로 파괴되면 마지막 진행값을 유지한다.
	TWeakObjectPtr<UInv_InventoryComponent> ItemCountInventory;

	// 전달받은 시점의 활성 퀘스트 중 타입·대상이 일치하는 항목만 완료한다.
	int32 CompleteEventQuests(EMetropiaQuestCompleteType CompleteType, FName TargetName, const TArray<FMetropiaActiveQuest>& EligibleQuests);
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	void HandlePostLoadMap(UWorld* LoadedWorld);

	// 전환 시작 전에 발급된 퀘스트만 판정한다. 목적지 BeginPlay 중 발급은 소급 완료하지 않는다.
	TArray<FMetropiaActiveQuest> PendingSceneChangeQuests;
	FDelegateHandle PreLoadMapHandle;
	FDelegateHandle PostLoadMapHandle;

	// Settings에서 지정한 퀘스트 정의 테이블
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> QuestTable;

	// Settings에서 지정한 진행 상태 DataAsset
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaQuestProgressDataAsset> ProgressDataAsset;
};
