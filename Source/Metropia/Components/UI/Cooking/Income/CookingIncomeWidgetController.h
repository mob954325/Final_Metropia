/*
* [260922] GameMode Money 구독 후 IncomeWidget에 반영하는 로직 구현
* [260922] 캐싱 오브젝트를 TWeakObjectPtr로 변경
* [260922] 별도 위젯 생성 대신 CookingMainWidget BindWidget 제어로 변경
* @date 2026-09-22
* [260929] 미니게임 시작 전엔 총 소지금, 시작 후엔 시작 시점 대비 현재 매출을 표시하도록 분기
* @date 2026-09-29
* [261006] 영업 종료 시 총 소지금 표시로 복귀, 소지금 조회를 GameProgressSubsystem으로 변경
* @date 2026-10-06
*/

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "CookingIncomeWidgetController.generated.h"

class AMeropiaCookingGameMode;
class AMetropiaCookingCustomerSpawner;
class UCookingMainWidget;

/**
 * @brief 요리 GameMode의 Money를 구독해 CookingMainWidget의 수익 표시를 갱신하는 컨트롤러 컴포넌트
 * @details CookingPlayerController에 붙는다. HUD가 생성한 CookingMainWidget만 참조하며,
 *          별도 UIncomeWidget 생성이나 뷰포트 추가는 수행하지 않는다.
 *          미니게임(손님 스폰) 진행 중에는 시작 시점 대비 매출, 시작 전과 종료 후에는 총 소지금을 표시한다.
 *          소지금 값은 UMetropiaGameProgressSubsystem::GetMoney로 조회하고, 변경 알림만 GameMode 델리게이트를 쓴다.
 * @date 2026-09-22
 * @authors 강성근
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UCookingIncomeWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UCookingIncomeWidgetController();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleMoneyChanged(int32 NewMoney, int32 Delta);

	UFUNCTION()
	void HandleCustomerSpawnStart(float SpawnDuration);

	UFUNCTION()
	void HandleCustomerSpawnEnd();

	void TryBindCustomerSpawner();
	void UpdateMoneyText(int32 NewMoney, int32 PositiveGain = 0);
	void ApplyCurrentMoney();
	int32 GetTotalMoney() const;
	UCookingMainWidget* GetCookingMainWidget();

	TWeakObjectPtr<AMeropiaCookingGameMode> CachedGameMode;

	TWeakObjectPtr<AMetropiaCookingCustomerSpawner> CachedCustomerSpawner;

	TWeakObjectPtr<UCookingMainWidget> CachedCookingMainWidget;

	FTimerHandle MainWidgetResolveTimer;

	FTimerHandle SpawnerResolveTimer;

	// 미니게임 진행 여부와 시작 시점의 Money. 진행 중에는 Money - RoundStartMoney를 매출로 표시한다.
	bool bRoundStarted = false;
	int32 RoundStartMoney = 0;
};
