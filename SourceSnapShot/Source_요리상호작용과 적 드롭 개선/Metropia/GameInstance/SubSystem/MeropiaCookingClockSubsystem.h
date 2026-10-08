#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MeropiaCookingClockSubsystem.generated.h"

/**
 * @brief 하루 중 가게의 영업 상태
 */
UENUM(BlueprintType)
enum class EMeropiaCookingShopPhase : uint8
{
	BeforeOpen,	// 개점 전
	Open,		// 영업 중
	AfterClose	// 마감 후
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeropiaCookingDayChanged, int32, NewDay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeropiaOnTimeOfDayChanged, int32, UpdateTimeOfDay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeropiaCookingShopPhaseChanged, EMeropiaCookingShopPhase, NewPhase);

/**
 * @brief 요리 레벨의 날짜(일차)와 하루 안의 시각을 보관하는 게임 인스턴스 서브시스템
 * @author 이성호 
 * @details 날짜가 레벨 전환을 넘어 유지되어야 하므로 GameMode가 아니라 GameInstance에 둔다
 *          시간 진행은 AdvanceMinutes()가 전부 담당하며 World/타이머에 의존하지 않는다.
 *          실제 타이머 구동은 AMeropiaCookingGameMode가 별도로 한다
 */
UCLASS()
class METROPIA_API UMeropiaCookingClockSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MinutesPerHour = 60;
	static constexpr int32 HoursPerDay = 24;
	static constexpr int32 MinutesPerDay = MinutesPerHour * HoursPerDay;

	/**
	 * @brief 시각을 Minutes 분만큼 진행시킨다.
	 * @details 0 이하는 무시한다. 자정을 넘기면 넘긴 날 수만큼 날짜가 오르고 그때마다 OnDayChanged가 발생한다.
	 *          영업 상태는 "진행이 끝난 시각" 기준으로만 다시 계산하므로, 개점/마감 이벤트를 빠짐없이 받으려면
	 *          한 번에 하루치를 건너뛰지 말고 잘게 진행시켜야 한다(게임모드 타이머는 1분씩 올린다).
	 */
	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void AdvanceMinutes(int32 Minutes);

	// 날짜는 그대로 두고 시각만 그날 00:00으로 되돌린다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void ResetTimeOfDay();

	// 날짜와 시각을 모두 초기화한다(1일차 00:00).
	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void ResetClock();

	/**
	 * @brief 영업 시작/종료 시각을 설정한다.
	 * @details 0 <= InOpenHour < InCloseHour <= 24 를 만족하지 않으면 경고만 남기고 무시한다.
	 */
	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void SetBusinessHours(int32 InOpenHour, int32 InCloseHour);

	// 1부터 시작하는 일차.
	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	int32 GetDay() const { return Day; }

	// 자정부터 지난 분(0 ~ 1439).
	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	int32 GetMinuteOfDay() const { return MinuteOfDay; }

	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	int32 GetHour() const { return MinuteOfDay / MinutesPerHour; }

	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	int32 GetMinute() const { return MinuteOfDay % MinutesPerHour; }

	// "09:30" 형태의 두 자리 정렬 시각. 일차 표기는 UI 쪽에서 붙인다.
	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	FText GetTimeOfDayText() const;

	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	EMeropiaCookingShopPhase GetShopPhase() const { return ShopPhase; }

	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	bool IsShopOpen() const { return ShopPhase == EMeropiaCookingShopPhase::Open; }

	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	int32 GetOpenHour() const { return OpenHour; }

	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	int32 GetCloseHour() const { return CloseHour; }

	// 하루가 넘어갈 때마다 발생한다. 하루 정산이 붙을 자리다.
	UPROPERTY(BlueprintAssignable, Category="Cooking|Clock")
	FMeropiaCookingDayChanged OnDayChanged;
	
	UPROPERTY(BlueprintAssignable, Category="Cooking|Clock")
	FMeropiaOnTimeOfDayChanged OnTimeOfDayChanged; 
	
	// 개점 전 / 영업 중 / 마감 후 사이를 오갈 때 발생한다. 손님 스폰이 붙을 자리다.
	UPROPERTY(BlueprintAssignable, Category="Cooking|Clock")
	FMeropiaCookingShopPhaseChanged OnShopPhaseChanged;

private:
	// 현재 시각 기준으로 영업 상태를 다시 계산하고, 바뀐 경우에만 OnShopPhaseChanged를 브로드캐스트한다.
	void RefreshShopPhase();

	EMeropiaCookingShopPhase CalculateShopPhase() const;

	int32 Day = 1;

	int32 MinuteOfDay = 0;

	int32 OpenHour = 9;

	int32 CloseHour = 18;

	EMeropiaCookingShopPhase ShopPhase = EMeropiaCookingShopPhase::BeforeOpen;
};
