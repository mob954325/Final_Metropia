#include "CookingMoneyWidget.h"

#include "Components/Overlay.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/UI/Cooking/CookingMoneyGainPopupWidget.h"

void UCookingMoneyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UpdateMoneyText(0);

	UWorld* World = GetWorld();
	CachedGameMode = IsValid(World)
		? Cast<AMeropiaCookingGameMode>(World->GetAuthGameMode())
		: nullptr;

	if (!IsValid(CachedGameMode))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UCookingMoneyWidget::NativeConstruct Cooking GameMode is unavailable."));
		return;
	}

	CachedGameMode->OnMoneyChanged.AddUniqueDynamic(
		this,
		&ThisClass::HandleMoneyChanged);
	UpdateMoneyText(CachedGameMode->GetMoney());
}

void UCookingMoneyWidget::NativeDestruct()
{
	if (IsValid(CachedGameMode))
	{
		CachedGameMode->OnMoneyChanged.RemoveDynamic(
			this,
			&ThisClass::HandleMoneyChanged);
		CachedGameMode = nullptr;
	}

	Super::NativeDestruct();
}

void UCookingMoneyWidget::HandleMoneyChanged(int32 NewMoney, int32 Delta)
{
	UpdateMoneyText(NewMoney);

	if (!bShowHudGainPopup
		|| Delta <= 0
		|| !IsValid(PopupOverlay)
		|| !MoneyGainPopupWidgetClass)
	{
		return;
	}

	APlayerController* OwningPlayer = GetOwningPlayer();
	if (!IsValid(OwningPlayer))
	{
		return;
	}

	UCookingMoneyGainPopupWidget* PopupWidget =
		CreateWidget<UCookingMoneyGainPopupWidget>(
			OwningPlayer,
			MoneyGainPopupWidgetClass);
	if (!IsValid(PopupWidget))
	{
		return;
	}

	PopupOverlay->AddChildToOverlay(PopupWidget);
	PopupWidget->ShowGain(Delta);
}

void UCookingMoneyWidget::UpdateMoneyText(int32 NewMoney)
{
	if (IsValid(MoneyText))
	{
		MoneyText->SetText(FText::AsNumber(NewMoney));
	}
}
