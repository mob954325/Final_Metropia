/*
* [261023] 감마 버튼을 옵션 컨트롤러 초기화에 전달
* [261023] Back 및 ESC로 닫을 때 옵션 컨트롤러의 변경사항 확인 처리 사용
* @date 2026-10-23
* [261002] 해상도·전체화면 적용 버튼(Widget_ApplyResolution)을 컨트롤러에 전달
* [261021] 활성화 시 컨트롤러에 알려 인게임 일시정지, ESC로 닫히게 뒤로가기 처리 켬 (KAN-1020)
* @date 2026-10-02
* @date 2026-10-21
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

UMetropiaOptionWidget::UMetropiaOptionWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 열려 있을 때 ESC(CommonUI 뒤로가기)를 누르면 닫힌다. 게임이 멈춰 있어도 UI 입력이라 동작한다.
	bIsBackHandler = true;
}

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
		Widget_ApplyResolution.Get(),
		Widget_Gamma->Button.Get());
}

void UMetropiaOptionWidget::ResumeWidget_Implementation()
{
	IWidgetResumeInterface::ResumeWidget_Implementation();
	if (UMetropiaOptionWidgetController* Controller = UMetropiaWidgetFunctionLibrary::GetOptionWidgetControllerComponent(this))
	{
		Controller->RequestCloseOptionWidget();
	}
}

bool UMetropiaOptionWidget::NativeOnHandleBackAction()
{
	ResumeWidget_Implementation();
	return true;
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

void UMetropiaOptionWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	if (UMetropiaOptionWidgetController* Controller = UMetropiaWidgetFunctionLibrary::GetOptionWidgetControllerComponent(this))
	{
		Controller->HandleOptionWidgetActivated();
	}
}

void UMetropiaOptionWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
}
