/*
* [260922] GameMode Money 구독 후 IncomeWidget에 반영하는 로직 구현
* [260922] 캐싱 오브젝트를 TWeakObjectPtr로 변경
* [260922] 별도 위젯 생성 대신 CookingMainWidget BindWidget 제어로 변경
* @date 2026-09-22
*/

// Fill out your copyright notice in the Description page of Project Settings.


#include "CookingIncomeWidgetController.h"

#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/UI/Cooking/MainOverlay/CookingMainWidget.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"

// Sets default values for this component's properties
UCookingIncomeWidgetController::UCookingIncomeWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// Called when the game starts
void UCookingIncomeWidgetController::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	AMeropiaCookingGameMode* GameMode = IsValid(World) ? Cast<AMeropiaCookingGameMode>(World->GetAuthGameMode()) : nullptr;

	if (!IsValid(GameMode))
	{
		UE_LOG(LogTemp, Warning, TEXT("UCookingMoneyWidgetController::BeginPlay Cooking GameMode is unavailable."));
		return;
	}

	CachedGameMode = GameMode;
	GameMode->OnMoneyChanged.AddUniqueDynamic(this, &ThisClass::HandleMoneyChanged);
	UpdateMoneyText(GameMode->GetMoney());

	if (!CachedCookingMainWidget.IsValid())
	{
		World->GetTimerManager().SetTimer(MainWidgetResolveTimer, this, &ThisClass::ApplyCurrentMoney, 0.1f, true);
	}
}

void UCookingIncomeWidgetController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AMeropiaCookingGameMode* GameMode = CachedGameMode.Get())
	{
		GameMode->OnMoneyChanged.RemoveDynamic(this, &ThisClass::HandleMoneyChanged);
		CachedGameMode.Reset();
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MainWidgetResolveTimer);
	}

	CachedCookingMainWidget.Reset();

	Super::EndPlay(EndPlayReason);
}

void UCookingIncomeWidgetController::HandleMoneyChanged(int32 NewMoney, int32 Delta)
{
	UpdateMoneyText(NewMoney);
}

void UCookingIncomeWidgetController::UpdateMoneyText(int32 NewMoney)
{
	if (UCookingMainWidget* MainWidget = GetCookingMainWidget())
	{
		MainWidget->SetIncomeText(FText::AsNumber(NewMoney));
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(MainWidgetResolveTimer);
		}
	}
}

void UCookingIncomeWidgetController::ApplyCurrentMoney()
{
	if (AMeropiaCookingGameMode* GameMode = CachedGameMode.Get())
	{
		UpdateMoneyText(GameMode->GetMoney());
	}
}

UCookingMainWidget* UCookingIncomeWidgetController::GetCookingMainWidget()
{
	if (UCookingMainWidget* MainWidget = CachedCookingMainWidget.Get())
	{
		return MainWidget;
	}

	const APlayerController* OwningPlayer = Cast<APlayerController>(GetOwner());
	const AMetropiaHUD* MetropiaHUD = IsValid(OwningPlayer) ? Cast<AMetropiaHUD>(OwningPlayer->GetHUD()) : nullptr;
	UCookingMainWidget* MainWidget = IsValid(MetropiaHUD) ? Cast<UCookingMainWidget>(MetropiaHUD->WidgetOverlay) : nullptr;
	CachedCookingMainWidget = MainWidget;
	return MainWidget;
}
