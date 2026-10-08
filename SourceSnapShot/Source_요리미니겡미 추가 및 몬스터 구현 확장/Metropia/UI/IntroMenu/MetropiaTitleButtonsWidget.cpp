#include "MetropiaTitleButtonsWidget.h"

#include "Components/Button.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaTitleButtonsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	TArray<UButton*> Buttons =
	{
		StartButton.Get(),
		SettingButton.Get(),
		CreditButton.Get(),
		ExitButton.Get()
	};

	for (UButton* Button : Buttons)
	{
		if (IsValid(Button))
		{
			Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleButtonHovered);
			Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleButtonClicked);
		}
	}
}

void UMetropiaTitleButtonsWidget::HandleButtonHovered()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Moving")));
}

void UMetropiaTitleButtonsWidget::HandleButtonClicked()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Enter")));
}
