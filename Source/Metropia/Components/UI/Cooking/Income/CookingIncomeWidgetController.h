/*
* [260922] GameMode Money 구독 후 IncomeWidget에 반영하는 로직 구현
* [260922] 캐싱 오브젝트를 TWeakObjectPtr로 변경
* [260922] 별도 위젯 생성 대신 CookingMainWidget BindWidget 제어로 변경
* @date 2026-09-22
*/

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "CookingIncomeWidgetController.generated.h"

class AMeropiaCookingGameMode;
class UCookingMainWidget;

/**
 * @brief 요리 GameMode의 Money를 구독해 CookingMainWidget의 수익 표시를 갱신하는 컨트롤러 컴포넌트
 * @details CookingPlayerController에 붙는다. HUD가 생성한 CookingMainWidget만 참조하며,
 *          별도 UIncomeWidget 생성이나 뷰포트 추가는 수행하지 않는다.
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

	void UpdateMoneyText(int32 NewMoney);
	void ApplyCurrentMoney();
	UCookingMainWidget* GetCookingMainWidget();

	TWeakObjectPtr<AMeropiaCookingGameMode> CachedGameMode;

	TWeakObjectPtr<UCookingMainWidget> CachedCookingMainWidget;

	FTimerHandle MainWidgetResolveTimer;
};
