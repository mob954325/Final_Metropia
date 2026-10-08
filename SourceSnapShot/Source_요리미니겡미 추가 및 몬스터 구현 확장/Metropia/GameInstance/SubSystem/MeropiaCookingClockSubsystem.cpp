#include "MeropiaCookingClockSubsystem.h"

void UMeropiaCookingClockSubsystem::AdvanceMinutes(int32 Minutes)
{
	if (Minutes <= 0)
	{
		return;
	}

	MinuteOfDay += Minutes;
	OnTimeOfDayChanged.Broadcast(Minutes);
	
	const int32 DaysPassed = MinuteOfDay / MinutesPerDay;
	MinuteOfDay %= MinutesPerDay;

	// 하루를 여러 번 건너뛰어도 하루마다 한 번씩 알린다(정산 훅이 날짜를 빠뜨리지 않도록).
	for (int32 PassedIndex = 0; PassedIndex < DaysPassed; ++PassedIndex)
	{
		++Day;
		OnDayChanged.Broadcast(Day);
	}

	RefreshShopPhase();
}

void UMeropiaCookingClockSubsystem::ResetTimeOfDay()
{
	MinuteOfDay = 0;
	RefreshShopPhase();
}

void UMeropiaCookingClockSubsystem::ResetClock()
{
	const int32 PreviousDay = Day;

	Day = 1;
	MinuteOfDay = 0;
	RefreshShopPhase();

	if (PreviousDay != Day)
	{
		OnDayChanged.Broadcast(Day);
	}
}

void UMeropiaCookingClockSubsystem::SetBusinessHours(int32 InOpenHour, int32 InCloseHour)
{
	const bool bValidRange = InOpenHour >= 0 && InCloseHour <= HoursPerDay && InOpenHour < InCloseHour;
	if (!bValidRange)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("MeropiaCookingClock : Business hours %d-%d are out of range, keeping %d-%d."),
			InOpenHour, InCloseHour, OpenHour, CloseHour);
		return;
	}

	OpenHour = InOpenHour;
	CloseHour = InCloseHour;

	RefreshShopPhase();
}

FText UMeropiaCookingClockSubsystem::GetTimeOfDayText() const
{
	return FText::FromString(FString::Printf(TEXT("%02d:%02d"), GetHour(), GetMinute()));
}

void UMeropiaCookingClockSubsystem::RefreshShopPhase()
{
	const EMeropiaCookingShopPhase NewPhase = CalculateShopPhase();
	if (NewPhase == ShopPhase)
	{
		return;
	}

	ShopPhase = NewPhase;
	OnShopPhaseChanged.Broadcast(ShopPhase);
}

EMeropiaCookingShopPhase UMeropiaCookingClockSubsystem::CalculateShopPhase() const
{
	if (MinuteOfDay < OpenHour * MinutesPerHour)
	{
		return EMeropiaCookingShopPhase::BeforeOpen;
	}

	if (MinuteOfDay >= CloseHour * MinutesPerHour)
	{
		return EMeropiaCookingShopPhase::AfterClose;
	}

	return EMeropiaCookingShopPhase::Open;
}
