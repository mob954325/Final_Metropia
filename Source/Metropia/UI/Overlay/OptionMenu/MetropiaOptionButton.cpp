/*
* [261006] 호버 시 UI_Menu_Moving, 누름 시 UI_Menu_Enter 재생
* @date 2026-10-06
*/

#include "MetropiaOptionButton.h"

#include "Components/Button.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaOptionButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(Button))
	{
		Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnPressed.AddUniqueDynamic(this, &ThisClass::HandleButtonPressed);
	}
}

void UMetropiaOptionButton::HandleButtonHovered()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Moving")));
}

void UMetropiaOptionButton::HandleButtonPressed()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Enter")));
}

