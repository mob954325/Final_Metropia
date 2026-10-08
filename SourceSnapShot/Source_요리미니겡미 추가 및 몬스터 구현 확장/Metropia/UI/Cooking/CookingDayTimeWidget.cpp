#include "CookingDayTimeWidget.h"

#include "Components/TextBlock.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingClockSubsystem.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UCookingDayTimeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	UWorld* World = GetWorld();
	UGameInstance* OwningGameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	CachedClock = OwningGameInstance != nullptr
				? OwningGameInstance->GetSubsystem<UMeropiaCookingClockSubsystem>()
				: nullptr;		
	
	if (CachedClock == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("CookingDayTimeWidget : MeropiaCookingClockSubsystem is unavailable, the authored."));
		return;
	}
	
	CachedClock->OnDayChanged.AddUniqueDynamic(this, &UCookingDayTimeWidget::UpdateDay);
	CachedClock->OnTimeOfDayChanged.AddUniqueDynamic(this, &UCookingDayTimeWidget::UpdateTimeOfDay);
	
	UpdateDay(CachedClock->GetDay());
	UpdateTimeOfDay(CachedClock->GetMinuteOfDay());
}

void UCookingDayTimeWidget::NativeDestruct()
{
	if (CachedClock != nullptr)
	{
		CachedClock->OnDayChanged.RemoveDynamic(this, &UCookingDayTimeWidget::UpdateDay);
		CachedClock->OnTimeOfDayChanged.RemoveDynamic(this, &UCookingDayTimeWidget::UpdateTimeOfDay);
		CachedClock = nullptr;
	}
	
	Super::NativeDestruct();	
}

void UCookingDayTimeWidget::UpdateDay(int32 NewDay)
{
	if (DayText != nullptr)
	{
		DayText->SetText(FText::Format(DayTextFormat, NewDay));
	}

	// UpdateDay가 같은 값으로 다시 불릴 수 있고, 레벨 첫 진입에도 불린다.
	// 하루가 실제로 넘어간 경우에만 종료음을 울린다.
	if (CachedDayForSound > 0 && NewDay != CachedDayForSound)
	{
		UMetropiaSoundFunctionLibrary::PlayUISound(this, MetropiaCookingSoundIds::UI_DayEnd);
	}
	CachedDayForSound = NewDay;
}

void UCookingDayTimeWidget::UpdateTimeOfDay(int32 NewMinuteOfDay)
{
	if (CachedClock == nullptr)
	{
		return;
	}

	if (TimeText != nullptr)
	{
		TimeText->SetText(CachedClock->GetTimeOfDayText());
	}
}
