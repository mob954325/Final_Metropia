#include "MeropiaCookingGameMode.h"

#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingClockSubsystem.h"

namespace MeropiaCookingGameMode_Private
{
	// 하루를 아주 짧게 설정해도 타이머가 프레임당 수십 번 도는 일이 없도록 하한을 둔다.
	constexpr float MinClockTimerRate = 0.01f;
}

AMeropiaCookingGameMode::AMeropiaCookingGameMode()
{
	static ConstructorHelpers::FObjectFinder<UDataTable> ItemCatalogFinder(
		TEXT("/Game/Blueprints/DT_ItemCatalog.DT_ItemCatalog"));
	if (ItemCatalogFinder.Succeeded())
	{
		ItemCatalogDataTable = ItemCatalogFinder.Object;
	}
}

int32 AMeropiaCookingGameMode::FindItemPrice(FName ItemId) const
{
	if (!IsValid(ItemCatalogDataTable))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingGameMode::FindItemPrice ItemCatalogDataTable is not set. ItemId=%s"),
			*ItemId.ToString());
		return 0;
	}

	if (ItemId.IsNone())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingGameMode::FindItemPrice ItemId is None."));
		return 0;
	}

	const FInv_ItemCatalogRow* ItemRow = ItemCatalogDataTable->FindRow<FInv_ItemCatalogRow>(
		ItemId,
		TEXT("AMeropiaCookingGameMode::FindItemPrice"),
		false);
	if (!ItemRow)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingGameMode::FindItemPrice catalog row was not found. ItemId=%s"),
			*ItemId.ToString());
		return 0;
	}

	if (ItemRow->Price < 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingGameMode::FindItemPrice negative price was clamped to zero. ItemId=%s Price=%d"),
			*ItemId.ToString(),
			ItemRow->Price);
	}

	return FMath::Max(0, ItemRow->Price);
}

void AMeropiaCookingGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UMeropiaCookingClockSubsystem* Clock = GetClockSubsystem())
	{
		Clock->SetBusinessHours(OpenHour, CloseHour);

		if (bResetTimeOfDayOnLevelStart)
		{
			Clock->ResetTimeOfDay();
		}
	}

	StartClock();

	UMetropiaSoundFunctionLibrary::PlayBGM(this, MetropiaCookingSoundIds::BGM_Main);
	UMetropiaSoundFunctionLibrary::PlayAMB(this, MetropiaCookingSoundIds::AMB_Kitchen);
	
	CreateGameTimeLimitTimer();
}

void AMeropiaCookingGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopClock();

	UMetropiaSoundFunctionLibrary::StopBGM(this);
	UMetropiaSoundFunctionLibrary::StopAMB(this);

	Super::EndPlay(EndPlayReason);
}

void AMeropiaCookingGameMode::AddScore(int32 Amount)
{
	Score += Amount;
	UE_LOG(LogTemp, Display, TEXT("Score up : %d"), Score);

	// OnMoneyChanged와 대칭으로 둔다. 지금 구독자는 없지만, 점수 UI가 생길 때
	// 호출부를 찾아다니지 않아도 되도록 여기서 한 번만 알린다.
	OnScoreChanged.Broadcast(Score, Amount);
}

void AMeropiaCookingGameMode::SetMoney(int32 NewMoney)
{
	if (Money == NewMoney)
	{
		return;
	}

	const int32 Delta = NewMoney - Money;
	Money = NewMoney;
	OnMoneyChanged.Broadcast(Money, Delta);
}

UMeropiaCookingClockSubsystem* AMeropiaCookingGameMode::GetClockSubsystem() const
{
	UGameInstance* OwningGameInstance = GetGameInstance();
	return IsValid(OwningGameInstance) ? OwningGameInstance->GetSubsystem<UMeropiaCookingClockSubsystem>() : nullptr;
}

/**
 * @brief 게임 내 1분마다 한 번 도는 루프 타이머를 건다.
 * @details AMetropiaDungeonGameMode::SetBoardTimer()와 같은 패턴(CreateWeakLambda + 루프 타이머)이다.
 *          매 발화마다 정확히 1분씩만 올리므로 하루 길이를 어떻게 잡아도 시각이 어긋나 누적되지 않는다.
 */
void AMeropiaCookingGameMode::StartClock()
{
	StopClock();

	if (RealSecondsPerGameDay <= 0.f)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("MeropiaCookingGameMode : RealSecondsPerGameDay is %.2f, the cooking clock stays paused."),
			RealSecondsPerGameDay);
		return;
	}

	if (GetClockSubsystem() == nullptr)
	{
		UE_LOG(LogTemp, Error,
			TEXT("MeropiaCookingGameMode : MeropiaCookingClockSubsystem is unavailable, the cooking clock stays paused."));
		return;
	}

	const float SecondsPerGameMinute = FMath::Max(
		RealSecondsPerGameDay / static_cast<float>(UMeropiaCookingClockSubsystem::MinutesPerDay),
		MeropiaCookingGameMode_Private::MinClockTimerRate);

	GetWorldTimerManager().SetTimer(
		ClockTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (UMeropiaCookingClockSubsystem* Clock = GetClockSubsystem())
			{
				Clock->AdvanceMinutes(1);
			}
		}),
		SecondsPerGameMinute,
		true);
}

void AMeropiaCookingGameMode::StopClock()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ClockTimerHandle);
	}
}

void AMeropiaCookingGameMode::CreateGameTimeLimitTimer()
{
	GetWorldTimerManager().SetTimer(
	    GameLimitTimerHandle, 
	    this,
		&ThisClass::ReachedGameLimit, 
		60.f);
}

void AMeropiaCookingGameMode::ReachedGameLimit()
{
	OnGameLimitTimerEnd.Broadcast(); // NOTE 1분 타이머 종료 시 실행 : Cooking Level -> Intro Level
}
