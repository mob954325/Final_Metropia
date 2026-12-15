/*
* [261103] 완료 ID까지 모두 초기화하는 ResetAllProgress 추가
* [261028] 소지금 변경 시 공통 알림 추가
* [261014] 튜토리얼 서브시스템의 완료 ID 기록 기능(Is/Mark/Reset…ProgressCompleted)을 이관
*/
// @date 2026-10-14
// @date 2026-10-28
// @date 2026-11-03
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaGameProgressSubsystem.generated.h"

/**
 * @brief 전투와 경영 레벨 사이에서 누적 돈과 게임 완료 상태를 유지한다.
 * @details 튜토리얼·퀘스트 등 완료한 진행 ID도 여기에 기록한다. 실행 단발성이며 영구 저장은 SaveGame을 써야 한다.
 * @author 이성호, 강성근
 */
UCLASS()
class METROPIA_API UMetropiaGameProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 레벨과 관계없이 소지금이 실제로 바뀌면 UI에 알린다.
	DECLARE_MULTICAST_DELEGATE(FOnMoneyChanged);
	FOnMoneyChanged OnMoneyChanged;

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	int32 GetMoney() const { return Money; }

	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	void SetMoney(int32 NewMoney);

	// 기준 금액을 초과한 최초 판정에서만 완료 상태를 저장하고 참을 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	bool TryCompleteGame(int32 TargetMoney);

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	bool IsGameCompleted() const { return bGameCompleted; }

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	bool IsAdditionalGoalProcessed() const { return bAdditionalGoalProcessed; }

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	bool IsAdditionalGoalPending() const { return bAdditionalGoalPending; }

	void MarkAdditionalGoalPending() { if (!bAdditionalGoalProcessed) { bAdditionalGoalPending = true; } }
	void MarkAdditionalGoalProcessed() { bAdditionalGoalPending = false; bAdditionalGoalProcessed = true; }

	// 같은 레벨에서 새 게임을 시작할 때 가게 외형도 초기화하도록 알린다.
	DECLARE_MULTICAST_DELEGATE(FOnProgressReset);
	FOnProgressReset OnProgressReset;

	// 새 게임을 시작할 때만 호출하며 일반 레벨 전환에서는 초기화하지 않는다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	void ResetProgress();

	// [261103] ResetProgress에 더해 완료한 진행 ID까지 비운다. 인트로 메뉴 진입처럼 모든 진행 정보를 처음으로 되돌릴 때 사용한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	void ResetAllProgress();

	// 요리 게임모드가 시작될 때 방문을 기록한다.
	void RegisterCookingLevelVisit();

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	int32 GetCookingLevelVisitCount() const { return CookingLevelVisitCount; }

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	bool IsFirstCookingLevelVisit() const { return CookingLevelVisitCount == 1; }

	// 방문 횟수와 별개로 첫 영업의 시작 여부를 레벨 이동 동안 유지한다.
	bool HasStartedCookingBusiness() const { return bCookingBusinessStarted; }
	void MarkCookingBusinessStarted() { bCookingBusinessStarted = true; }

	// 특정 진행 ID가 완료되었는지 확인
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	bool IsProgressCompleted(FName ProgressId) const;

	// 특정 진행 ID 완료 처리
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	void MarkProgressCompleted(FName ProgressId);

	// 특정 진행 ID의 완료 상태 제거. ResetProgress(새 게임 초기화)와 이름이 겹치지 않도록 Completed를 붙였다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	void ResetProgressCompleted(FName ProgressId);

	// 모든 진행 ID의 완료 상태 제거
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	void ResetAllProgressCompleted();

private:
	// 완료한 진행 ID의 런타임 저장소
	UPROPERTY()
	TSet<FName> CompletedProgressIds;

	UPROPERTY(Transient)
	int32 Money = 0;

	UPROPERTY(Transient)
	bool bGameCompleted = false;

	UPROPERTY(Transient)
	int32 CookingLevelVisitCount = 0;

	UPROPERTY(Transient)
	bool bCookingBusinessStarted = false;

	// 추가 목표 연출 처리 기록은 레벨 이동 동안 유지하고 새 게임에서 초기화한다.
	UPROPERTY(Transient)
	bool bAdditionalGoalProcessed = false;

	UPROPERTY(Transient)
	bool bAdditionalGoalPending = false;
};
