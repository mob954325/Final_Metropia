/*
* [261109] 완료 즉시 제거·다음 퀘스트 발급 방식으로 변경하고 3초 유지·FadeOut 대기 상태 제거
* [261109] 레벨 진입 시 퀘스트 재발급(ForceIssueQuest) 제거
* @date 2026-11-09
* [261105] 플로우 에셋의 이벤트 설정으로 활성 퀘스트 완료 처리
* @date 2026-11-05
* [261103] 카테고리별 진행 상태를 처음으로 되돌리는 ResetFlow 추가
* [261015] 레벨별 자동 발급·완료 3초 유지·금액 반복 분기 플로우 추가
* [261015] 지정 레벨 진입 시 퀘스트 무조건 재발급 추가
* [261016] 완료 퀘스트 제거 전 UI FadeOut 종료까지 대기(제한 시간 후 강제 제거)
*/
// @date 2026-10-15
// @date 2026-11-03
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaQuestTypes.h"
#include "MetropiaQuestFlowSubsystem.generated.h"

class UMetropiaQuestSubsystem;
class UMetropiaGameProgressSubsystem;
class UMetropiaQuestFlowDataAsset;
class UWorld;
struct FActorsInitializedParams;

// 카테고리마다 독립적으로 보관하는 런타임 진행 상태
struct FMetropiaQuestCategoryFlowState
{
	FName CurrentQuestId;
	int32 QuestIndex = 0;
	bool bStarted = false;
	bool bFinished = false;
	bool bWaitingForEntry = false;
};

/**
 * @brief Cooking·Dungeon별 퀘스트 순서와 완료 후 전환을 관리한다.
 * @details 해당 종류의 레벨 최초 진입 시 시작한다. 퀘스트가 완료되면 즉시 제거하고 다음 퀘스트를 발급한다.
 *          완료·FadeOut 연출은 퀘스트 목록 UI가 OnQuestCompleted를 받아 따로 재생한다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestFlowSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintPure, Category="Metropia|Quest|Flow")
	FName GetCurrentQuestId(EMetropiaQuestDisplayLevel DisplayLevel) const;

	UFUNCTION(BlueprintPure, Category="Metropia|Quest|Flow")
	bool IsFlowFinished(EMetropiaQuestDisplayLevel DisplayLevel) const;

	// [261103] 새 게임 시작 시 두 카테고리의 진행 상태와 완료 대기 타이머를 처음으로 되돌린다. 퀘스트 목록은 QuestSubsystem이 따로 비운다.
	void ResetFlow();

	// 알림 시점의 활성 퀘스트만 처리한다. 완료 이후의 금액 분기와 유지 연출은 기존 경로를 사용한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest|Flow")
	void NotifyFlowEvent(EMetropiaQuestFlowEvent Event);

private:
	bool ValidateFlow() const;
	const TArray<FName>& GetQuestIds(EMetropiaQuestDisplayLevel DisplayLevel) const;
	FMetropiaQuestCategoryFlowState& GetState(EMetropiaQuestDisplayLevel DisplayLevel);
	const FMetropiaQuestCategoryFlowState& GetState(EMetropiaQuestDisplayLevel DisplayLevel) const;
	void HandleWorldInitializedActors(const FActorsInitializedParams& Params);
	void HandleWorldBeginPlay(UWorld* World);
	void UnbindWorldBeginPlay();
	void TryStartCategory(EMetropiaQuestDisplayLevel DisplayLevel);
	bool IssueCurrentStep(EMetropiaQuestDisplayLevel DisplayLevel);

	UFUNCTION()
	void HandleQuestUpdated();

	void UpdateCategory(EMetropiaQuestDisplayLevel DisplayLevel);

	// 완료된 현재 퀘스트의 다음 단계(금액 분기·강제 시작점 변경 포함)를 정해 즉시 제거하고 다음 퀘스트를 발급한다.
	void AdvanceAfterCompletion(EMetropiaQuestDisplayLevel DisplayLevel);

	// 다른 카테고리의 현재 퀘스트를 연출 없이 제거하고 지정 퀘스트부터 다시 진행한다.
	void RestartOtherCategory(FName QuestId);

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaQuestSubsystem> QuestSubsystem;

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaGameProgressSubsystem> GameProgressSubsystem;

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaQuestFlowDataAsset> FlowData;

	FMetropiaQuestCategoryFlowState CookingState;
	FMetropiaQuestCategoryFlowState DungeonState;
	TArray<FName> EmptyQuestIds;
	bool bFlowValid = false;
	bool bUpdatingFlow = false;
	TWeakObjectPtr<UWorld> BoundWorld;
	FDelegateHandle WorldInitializedHandle;
	FDelegateHandle WorldBeginPlayHandle;
};
