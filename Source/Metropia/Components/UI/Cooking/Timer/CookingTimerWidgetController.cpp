/*
* [261030] 장사 종료 시 남은 시간 갱신 타이머 해제 및 UI 숨김
* @date 2026-10-30
*/

/*
 * [260922] 손님 스폰 시작 델리게이트를 구독해 남은 시간을 UI에 표시
 * [260922] 남은 시간 비율을 게이지바에 반영
* @date 2026-09-22
 * [260928] 손님 스폰 시작(미니게임 시작) 시 요리 메인 위젯 등장 애니메이션 재생
* @date 2026-09-28
*/


#include "CookingTimerWidgetController.h"

#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Metropia/UI/Cooking/MainOverlay/CookingMainWidget.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "TimerManager.h"

UCookingTimerWidgetController::UCookingTimerWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCookingTimerWidgetController::BeginPlay()
{
	Super::BeginPlay();

	TryBindCustomerSpawner();
	if (!CachedCustomerSpawner.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				SpawnerResolveTimer,
				this,
				&ThisClass::TryBindCustomerSpawner,
				0.1f,
				true);
		}
	}
}

void UCookingTimerWidgetController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get())
	{
		CustomerSpawner->OnCustomerSpawnStartSignature.RemoveDynamic(
			this,
			&ThisClass::HandleCustomerSpawnStart);
		CustomerSpawner->OnCustomerSpawnEndSignature.RemoveDynamic(
			this,
			&ThisClass::HandleCustomerSpawnEnd);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnerResolveTimer);
		World->GetTimerManager().ClearTimer(RemainTimeUpdateTimer);
	}

	CachedCustomerSpawner.Reset();
	CachedCookingMainWidget.Reset();

	Super::EndPlay(EndPlayReason);
}

void UCookingTimerWidgetController::HandleCustomerSpawnStart(float SpawnDuration)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RemainTimeUpdateTimer);
		SpawnDurationSeconds = FMath::Max(0.0f, SpawnDuration);
		SpawnEndTimeSeconds = World->GetTimeSeconds() + SpawnDurationSeconds;
		UpdateRemainTimeText();

		// 미니게임 시작: 숨겨둔 주문 목록·남은 시간 바 등장
		if (UCookingMainWidget* MainWidget = GetCookingMainWidget())
		{
			MainWidget->PlayIntroAnimation();
		}

		if (SpawnDurationSeconds > 0.0f)
		{
			World->GetTimerManager().SetTimer(
				RemainTimeUpdateTimer,
				this,
				&ThisClass::UpdateRemainTimeText,
				1.0f,
				true);
		}
	}
}

void UCookingTimerWidgetController::HandleCustomerSpawnEnd()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RemainTimeUpdateTimer);
	}

	if (UCookingMainWidget* MainWidget = GetCookingMainWidget())
	{
		MainWidget->HideRemainTime();
	}
}

void UCookingTimerWidgetController::TryBindCustomerSpawner()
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
	CustomerSpawner->OnCustomerSpawnStartSignature.AddUniqueDynamic(
		this,
		&ThisClass::HandleCustomerSpawnStart);
	CustomerSpawner->OnCustomerSpawnEndSignature.AddUniqueDynamic(
		this,
		&ThisClass::HandleCustomerSpawnEnd);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnerResolveTimer);
	}
}

void UCookingTimerWidgetController::UpdateRemainTimeText()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	const float RemainSeconds = FMath::Max(0.0f, SpawnEndTimeSeconds - World->GetTimeSeconds());
	const int32 DisplaySeconds = FMath::CeilToInt(RemainSeconds);
	const int32 Minutes = DisplaySeconds / 60;
	const int32 Seconds = DisplaySeconds % 60;
	const float RemainRatio = SpawnDurationSeconds > 0.0f
		? RemainSeconds / SpawnDurationSeconds
		: 0.0f;

	if (UCookingMainWidget* MainWidget = GetCookingMainWidget())
	{
		MainWidget->SetRemainTimeText(FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds)));
		MainWidget->SetRemainTimeProgress(RemainRatio);
	}

	if (DisplaySeconds <= 0)
	{
		World->GetTimerManager().ClearTimer(RemainTimeUpdateTimer);
	}
}

UCookingMainWidget* UCookingTimerWidgetController::GetCookingMainWidget()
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

