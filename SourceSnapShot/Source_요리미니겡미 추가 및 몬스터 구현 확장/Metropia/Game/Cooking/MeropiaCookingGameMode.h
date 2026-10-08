#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MeropiaCookingGameMode.generated.h"

class UMeropiaCookingClockSubsystem;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCookingMoneyChanged, int32, NewMoney, int32, Delta);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCookingScoreChanged, int32, NewScore, int32, Delta);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameLimitTimerEnd);

/**
 * @brief 요리 레벨 진행(점수, 하루 시간 경과)을 담당하는 GameMode
 * @details 날짜/시각 자체는 UMeropiaCookingClockSubsystem이 들고 있고(레벨을 나가도 유지되어야 하므로),
 *          이 클래스는 그 시계를 실제로 굴리는 타이머만 담당한다.
 */
UCLASS()
class METROPIA_API AMeropiaCookingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMeropiaCookingGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category="Cooking|Score")
	void AddScore(int32 Amount);

	UFUNCTION(BlueprintPure, Category="Cooking|Score")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintCallable, Category="Cooking|Money")
	void SetMoney(int32 NewMoney);

	UFUNCTION(BlueprintPure, Category="Cooking|Money")
	int32 GetMoney() const { return Money; }

	UFUNCTION(BlueprintPure, Category="Cooking|Money")
	int32 FindItemPrice(FName ItemId) const;

	UPROPERTY(BlueprintAssignable, Category="Cooking|Money")
	FOnCookingMoneyChanged OnMoneyChanged;

	UPROPERTY(BlueprintAssignable, Category="Cooking|Score")
	FOnCookingScoreChanged OnScoreChanged;

	// 날짜/시각을 보관하는 서브시스템. GameInstance가 없는 상황(테스트 등)에서는 nullptr.
	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	UMeropiaCookingClockSubsystem* GetClockSubsystem() const;

	// 시계 타이머를 (재)시작한다. BeginPlay가 호출하며, 컷신/치트에서 직접 제어할 수 있도록 공개한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void StartClock();

	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void StopClock();
	
	// 게임 제한 시간 (1분) 이 끝났을 때 실행되는 델리게이트
	FOnGameLimitTimerEnd OnGameLimitTimerEnd; 

protected:
	// 게임 내 하루(24시간)가 흐르는 데 걸리는 현실 시간(초). 0 이하로 두면 시계를 굴리지 않는다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Clock", meta=(ClampMin="0.0"))
	float RealSecondsPerGameDay = 600.f;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Clock", meta=(ClampMin="0", ClampMax="23"))
	int32 OpenHour = 9;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Clock", meta=(ClampMin="1", ClampMax="24"))
	int32 CloseHour = 18;

	// 레벨에 들어올 때마다 시각을 그날 00:00으로 되돌린다. 날짜(일차)는 그대로 유지된다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Clock")
	bool bResetTimeOfDayOnLevelStart = true;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Money")
	TObjectPtr<UDataTable> ItemCatalogDataTable;

private:
	UPROPERTY(VisibleAnywhere, Category="Cooking|Score")
	int32 Score = 0;

	UPROPERTY(VisibleAnywhere, Category="Cooking|Money")
	int32 Money = 0;

	FTimerHandle ClockTimerHandle;
	
	void CreateGameTimeLimitTimer();	
	void ReachedGameLimit();	
	FTimerHandle GameLimitTimerHandle;
};
