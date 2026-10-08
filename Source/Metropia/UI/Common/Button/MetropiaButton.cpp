/*
* [261006] 호버 시 UI_Menu_Moving, 누름 시 UI_Menu_Enter 재생
* @date 2026-10-06
* [260930] WBP_Button의 C++ 부모 클래스 추가
* @date 2026-09-30
*/

#include "MetropiaButton.h"

#include "Components/Button.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(Button))
	{
		Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnPressed.AddUniqueDynamic(this, &ThisClass::HandleButtonPressed);
	}
}

void UMetropiaButton::HandleButtonHovered()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Moving")));
}

void UMetropiaButton::HandleButtonPressed()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Enter")));
}
