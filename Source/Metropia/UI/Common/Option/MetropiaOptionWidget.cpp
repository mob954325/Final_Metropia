/*
* [261002] 해상도·전체화면 적용 버튼(Widget_ApplyResolution)을 컨트롤러에 전달
* @date 2026-10-02
*/

#include "MetropiaOptionWidget.h"

#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/Components/UI/Common/MetropiaOptionWidgetController.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/UI/Overlay/OptionMenu/MetropiaOptionButton.h"
#include "CommonUI/Public/AnalogSlider.h"
#include "Components/TextBlock.h"

void UMetropiaOptionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UMetropiaOptionWidgetController* Controller = UMetropiaWidgetFunctionLibrary::GetOptionWidgetControllerComponent(this);
	if (!Controller)
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("NativeConstruct:: OptionWidgetController is invalid."));
		return;
	}
	
	Controller->InitializeOptionWidget(
		this,
		ComboBoxString_Resolution.Get(),
		CheckBox_FullScreen.Get(),
		AnalogSlider_Volume.Get(),
		Text_VolumeValueText.Get(),
		CheckBox_Mute.Get(),
		Widget_Back->Button.Get(),
		Widget_Lobby->Button.Get(),
		Widget_Exit->Button.Get(),
		Widget_ApplyResolution.Get());
}

void UMetropiaOptionWidget::ResumeWidget_Implementation()
{
	IWidgetResumeInterface::ResumeWidget_Implementation();
	DeactivateWidget();
}

void UMetropiaOptionWidget::QuitGame_Implementation()
{
	IWidgetQuitGameInterface::QuitGame_Implementation();
	UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Type::Quit, false);
}

// 로비에서 특정버튼을 숨기기위해 만든함수
void UMetropiaOptionWidget::SetLobbyButtonVisibility(const ESlateVisibility& InVisibility)
{
	Widget_Lobby->SetVisibility(InVisibility);
}

// 위와 마찬가지
void UMetropiaOptionWidget::SetExitButtonVisibility(const ESlateVisibility& InVisibility)
{
	Widget_Exit->SetVisibility(InVisibility);
}

void UMetropiaOptionWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
}
