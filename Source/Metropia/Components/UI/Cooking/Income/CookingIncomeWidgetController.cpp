/*
* [261103] 소지금 감소는 영업 여부와 관계없이 부호 있는 변화량으로 전달해 감소 연출을 재생
*/
/*
* [261001] 금액 갱신 시 미니게임 시작 여부를 전달해 라벨도 함께 전환
* [260922] GameMode Money 구독 후 IncomeWidget에 반영하는 로직 구현
* [260922] 캐싱 오브젝트를 TWeakObjectPtr로 변경
* [260929] 손님 스폰 시작(미니게임 시작)을 구독해 총 소지금 → 현재 매출 표시로 전환
* [261006] 영업 종료 구독으로 총 소지금 표시 복귀, 소지금 조회를 UMetropiaGameProgressSubsystem::GetMoney로 변경
* [261019] 금액 표시에 화폐 단위 "냥" 추가
* [261021] 매출 화폐 단위를 "냥" 제거
* @date 2026-10-19
*/

// Fill out your copyright notice in the Description page of Project Settings.


#include "CookingIncomeWidgetController.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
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
	UpdateMoneyText(GetTotalMoney());

	if (!CachedCookingMainWidget.IsValid())
	{
		World->GetTimerManager().SetTimer(MainWidgetResolveTimer, this, &ThisClass::ApplyCurrentMoney, 0.1f, true);
	}

	TryBindCustomerSpawner();
	if (!CachedCustomerSpawner.IsValid())
	{
		World->GetTimerManager().SetTimer(SpawnerResolveTimer, this, &ThisClass::TryBindCustomerSpawner, 0.1f, true);
	}
}

void UCookingIncomeWidgetController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCookingMainWidget* MainWidget = CachedCookingMainWidget.Get())
	{
		MainWidget->FinishIncomeFeedback();
	}
	if (AMeropiaCookingGameMode* GameMode = CachedGameMode.Get())
	{
		GameMode->OnMoneyChanged.RemoveDynamic(this, &ThisClass::HandleMoneyChanged);
		CachedGameMode.Reset();
	}

	if (AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get())
	{
		CustomerSpawner->OnCustomerSpawnStartSignature.RemoveDynamic(this, &ThisClass::HandleCustomerSpawnStart);
		CustomerSpawner->OnCustomerSpawnEndSignature.RemoveDynamic(this, &ThisClass::HandleCustomerSpawnEnd);
		CachedCustomerSpawner.Reset();
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MainWidgetResolveTimer);
		World->GetTimerManager().ClearTimer(SpawnerResolveTimer);
	}

	CachedCookingMainWidget.Reset();

	Super::EndPlay(EndPlayReason);
}

void UCookingIncomeWidgetController::HandleMoneyChanged(int32 NewMoney, int32 Delta)
{
	// 증가 연출은 영업 중에만 보이고, 감소(벽 교체 비용 등)는 영업 밖에서 일어나므로 항상 전달한다.
	UpdateMoneyText(NewMoney, (Delta < 0 || bRoundStarted) ? Delta : 0);
}

void UCookingIncomeWidgetController::HandleCustomerSpawnStart(float SpawnDuration)
{
	// 미니게임 시작: 이 시점의 소지금을 기준으로 이후 매출만 표시한다.
	bRoundStarted = true;
	RoundStartMoney = GetTotalMoney();
	UpdateMoneyText(RoundStartMoney);
}

void UCookingIncomeWidgetController::HandleCustomerSpawnEnd()
{
	// 미니게임 종료: 라벨과 값을 총 소지금 표시로 되돌린다.
	bRoundStarted = false;
	UpdateMoneyText(GetTotalMoney());
}

void UCookingIncomeWidgetController::TryBindCustomerSpawner()
{
	if (CachedCustomerSpawner.IsValid())
	{
		return;
	}

	AMetropiaCookingCustomerSpawner* CustomerSpawner = Cast<AMetropiaCookingCustomerSpawner>(
		UGameplayStatics::GetActorOfClass(this, AMetropiaCookingCustomerSpawner::StaticClass()));
	if (!IsValid(CustomerSpawner))
	{
		return;
	}

	CachedCustomerSpawner = CustomerSpawner;
	CustomerSpawner->OnCustomerSpawnStartSignature.AddUniqueDynamic(this, &ThisClass::HandleCustomerSpawnStart);
	CustomerSpawner->OnCustomerSpawnEndSignature.AddUniqueDynamic(this, &ThisClass::HandleCustomerSpawnEnd);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnerResolveTimer);
	}
}

void UCookingIncomeWidgetController::UpdateMoneyText(int32 NewMoney, int32 Delta)
{
	if (UCookingMainWidget* MainWidget = GetCookingMainWidget())
	{
		// 시작 전·종료 후: 총 소지금 / 진행 중: 시작 시점 대비 매출
		const int32 DisplayMoney = bRoundStarted ? FMath::Max(0, NewMoney - RoundStartMoney) : NewMoney;
		MainWidget->SetIncomeAmount(DisplayMoney, bRoundStarted, Delta);
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(MainWidgetResolveTimer);
		}
	}
}

void UCookingIncomeWidgetController::ApplyCurrentMoney()
{
	UpdateMoneyText(GetTotalMoney());
}

int32 UCookingIncomeWidgetController::GetTotalMoney() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = IsValid(World) ? World->GetGameInstance() : nullptr;
	const UMetropiaGameProgressSubsystem* Progress = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>() : nullptr;
	return IsValid(Progress) ? Progress->GetMoney() : 0;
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
