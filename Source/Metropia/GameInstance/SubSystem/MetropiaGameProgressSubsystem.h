#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaGameProgressSubsystem.generated.h"

/** 
 * @brief 전투와 경영 레벨 사이에서 누적 돈과 게임 완료 상태를 유지한다. 
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaGameProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	int32 GetMoney() const { return Money; }

	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	void SetMoney(int32 NewMoney);

	// 기준 금액을 초과한 최초 판정에서만 완료 상태를 저장하고 참을 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	bool TryCompleteGame(int32 TargetMoney);

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	bool IsGameCompleted() const { return bGameCompleted; }

	// 새 게임을 시작할 때만 호출하며 일반 레벨 전환에서는 초기화하지 않는다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress")
	void ResetProgress();

	// 요리 게임모드가 시작될 때 방문을 기록한다.
	void RegisterCookingLevelVisit();

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	int32 GetCookingLevelVisitCount() const { return CookingLevelVisitCount; }

	UFUNCTION(BlueprintPure, Category="Metropia|Progress")
	bool IsFirstCookingLevelVisit() const { return CookingLevelVisitCount == 1; }

private:
	UPROPERTY(Transient)
	int32 Money = 0;

	UPROPERTY(Transient)
	bool bGameCompleted = false;

	UPROPERTY(Transient)
	int32 CookingLevelVisitCount = 0;
};
