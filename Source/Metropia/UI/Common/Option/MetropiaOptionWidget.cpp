/*
* [261106] 치트(Alt+J) 체크박스로 일반/고급 그래픽 탭 버튼·Q/E 전환 활성화 제어 (비활성 시 탭 버튼 Collapsed)
* @date 2026-11-06
*/
/*
* [261104] 체크박스·콤보·슬라이더 호버(UI_Menu_Moving)/누름(UI_Menu_Enter) 효과음 추가
* @date 2026-11-04
*/
/*
* [261104] Q/E 탭 전환이 양 끝에서 순환하지 않도록 변경
* @date 2026-11-04
*/
/*
* [261102] 시야거리·식생 제거, AA 방식 선택 및 아이콘 탭 지원
* @date 2026-11-02
*/
/*
* [261102] 일반 옵션 디자인을 보존하고 별도 고급 그래픽 WBP와 연결
* @date 2026-11-02
*/
/*
* [261102] 탭 전환 후 탭 버튼에 키보드 포커스를 유지
* @date 2026-11-02
* [261030] 고급 그래픽 옵션 및 일반/고급 탭 연결
* @date 2026-10-30
*/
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
#include "Components/Image.h"
#include "Components/WidgetSwitcher.h"
#include "InputCoreTypes.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/Components/UI/Common/MetropiaOptionWidgetController.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/UI/Overlay/OptionMenu/MetropiaOptionButton.h"
#include "CommonUI/Public/AnalogSlider.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Blueprint/WidgetTree.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Components/Cheat/MetropiaCheatControllerComponent.h"

UMetropiaOptionWidget::UMetropiaOptionWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 열려 있을 때 ESC(CommonUI 뒤로가기)를 누르면 닫힌다. 게임이 멈춰 있어도 UI 입력이라 동작한다.
	bIsBackHandler = true;
}

void UMetropiaOptionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CollectSoundControls();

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
		Widget_Gamma ? Widget_Gamma->Button.Get() : nullptr);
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
	ApplyOptionTabSwitchCheat();
	SelectOptionTab(0);

	if (UMetropiaOptionWidgetController* Controller = UMetropiaWidgetFunctionLibrary::GetOptionWidgetControllerComponent(this))
	{
		Controller->HandleOptionWidgetActivated();
	}
}

void UMetropiaOptionWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
}

FReply UMetropiaOptionWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (IsActivated() && (!WidgetStack_Popup || !WidgetStack_Popup->GetActiveWidget()))
	{
		if (UWidgetSwitcher* Switcher = Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("WidgetSwitcher_Options"))))
		{
			const FKey Key = InKeyEvent.GetKey();
			if ((Key == EKeys::Q || Key == EKeys::E) && Switcher->GetNumWidgets() > 0
				&& UMetropiaCheatControllerComponent::IsOptionTabSwitchEnabled())
			{
				if (!InKeyEvent.IsRepeat())
					SelectOptionTab(FMath::Clamp(Switcher->GetActiveWidgetIndex() + (Key == EKeys::E ? 1 : -1), 0, Switcher->GetNumWidgets() - 1)); // 양 끝에서 순환하지 않음
				return FReply::Handled();
			}
		}
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UMetropiaOptionWidget::SelectOptionTab(int32 Index)
{
	if (UWidgetSwitcher* Switcher = Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("WidgetSwitcher_Options"))))
	{
		Switcher->SetActiveWidgetIndex(Index);
		if (Widget_Gamma) Widget_Gamma->SetVisibility(Index == 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		// 숨겨진 페이지에 포커스가 남아 다음 Q/E 입력을 잃지 않게 한다.
		const FName TabButtonName = Index == 0 ? TEXT("Button_TabGeneral") : TEXT("Button_TabGraphics");
		if (UButton* TabButton = Cast<UButton>(GetWidgetFromName(TabButtonName)))
			TabButton->SetKeyboardFocus();

		const TCHAR* IconNames[] = { TEXT("Image_TabGeneral"), TEXT("Image_TabGraphics") };
		for (int32 Tab = 0; Tab < 2; ++Tab)
			if (UImage* Icon = Cast<UImage>(GetWidgetFromName(IconNames[Tab])))
				Icon->SetColorAndOpacity(Tab == Index ? FLinearColor(0.2f, 0.75f, 1.f) : FLinearColor(0.75f, 0.8f, 0.86f));
		CurrentOptionTab = Index;
		RefreshTabLabelColors();
	}
}

void UMetropiaOptionWidget::ApplyOptionTabSwitchCheat()
{
	const ESlateVisibility TabVisibility = UMetropiaCheatControllerComponent::IsOptionTabSwitchEnabled()
		? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
	const TCHAR* TabButtonNames[] = { TEXT("Button_TabGeneral"), TEXT("Button_TabGraphics") };
	for (const TCHAR* Name : TabButtonNames)
		if (UWidget* TabButton = GetWidgetFromName(Name))
			TabButton->SetVisibility(TabVisibility);
}

void UMetropiaOptionWidget::RefreshTabLabelColors()
{
	const bool bOriginalHeader = GetWidgetFromName(TEXT("Image_Background")) != nullptr;
	const TCHAR* Names[] = { TEXT("Text_TabGeneral"), TEXT("Text_TabGraphics") };
	for (int32 Tab = 0; Tab < 2; ++Tab)
	{
		UTextBlock* Label = Cast<UTextBlock>(GetWidgetFromName(Names[Tab]));
		if (!Label) continue;

		FLinearColor Color;
		if (Tab == CurrentOptionTab)
			Color = bOriginalHeader ? FLinearColor(0.2f, 0.75f, 1.f) : FLinearColor(0.03f, 0.25f, 0.36f);
		else if (Tab == HoveredOptionTab) // 선택되지 않은 탭에 호버 시 글자 톤 변경
			Color = bOriginalHeader ? FLinearColor(0.6f, 0.9f, 1.f) : FLinearColor(0.1f, 0.45f, 0.65f);
		else
			Color = bOriginalHeader ? FLinearColor(0.75f, 0.8f, 0.86f) : FLinearColor(0.25f, 0.29f, 0.35f);
		Label->SetColorAndOpacity(FSlateColor(Color));
	}
}

void UMetropiaOptionWidget::HandleTabGeneralHovered() { HoveredOptionTab = 0; RefreshTabLabelColors(); HandleTabButtonHovered(); }
void UMetropiaOptionWidget::HandleTabGeneralUnhovered() { HoveredOptionTab = INDEX_NONE; RefreshTabLabelColors(); }
void UMetropiaOptionWidget::HandleTabGraphicsHovered() { HoveredOptionTab = 1; RefreshTabLabelColors(); HandleTabButtonHovered(); }
void UMetropiaOptionWidget::HandleTabGraphicsUnhovered() { HoveredOptionTab = INDEX_NONE; RefreshTabLabelColors(); }

void UMetropiaOptionWidget::CollectSoundControls()
{
	SoundControls.Reset();
	HoveredSoundControls.Reset();

	// WBP_Button_Line1은 자체 효과음이 있고 중첩 위젯이라 트리 순회에 잡히지 않는다.
	const auto Collect = [this](UWidgetTree* Tree)
	{
		if (!Tree) return;
		Tree->ForEachWidget([this](UWidget* Widget)
		{
			if (Cast<UCheckBox>(Widget) || Cast<USlider>(Widget))
			{
				SoundControls.Add(Widget);
			}
			else if (UComboBoxString* Combo = Cast<UComboBoxString>(Widget))
			{
				SoundControls.Add(Combo);
				Combo->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleSoundComboSelectionChanged);
			}
		});
	};

	// 탭 버튼은 Button 자체 호버/누름 델리게이트를 사용한다.
	if (UButton* TabButton = Cast<UButton>(GetWidgetFromName(TEXT("Button_TabGeneral"))))
	{
		TabButton->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleTabGeneralHovered);
		TabButton->OnUnhovered.AddUniqueDynamic(this, &ThisClass::HandleTabGeneralUnhovered);
		TabButton->OnPressed.AddUniqueDynamic(this, &ThisClass::HandleTabButtonPressed);
	}
	if (UButton* TabButton = Cast<UButton>(GetWidgetFromName(TEXT("Button_TabGraphics"))))
	{
		TabButton->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleTabGraphicsHovered);
		TabButton->OnUnhovered.AddUniqueDynamic(this, &ThisClass::HandleTabGraphicsUnhovered);
		TabButton->OnPressed.AddUniqueDynamic(this, &ThisClass::HandleTabButtonPressed);
	}

	Collect(WidgetTree);
	if (const UUserWidget* AdvancedWidget = Cast<UUserWidget>(GetWidgetFromName(TEXT("Widget_AdvancedGraphics"))))
		Collect(AdvancedWidget->WidgetTree);
}

void UMetropiaOptionWidget::HandleTabButtonHovered()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Moving")));
}

void UMetropiaOptionWidget::HandleTabButtonPressed()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Enter")));
}

void UMetropiaOptionWidget::HandleSoundComboSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	// 코드로 값을 채울 때(Direct)는 재생하지 않는다.
	if (SelectionType != ESelectInfo::Direct)
		UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Enter")));
}

FReply UMetropiaOptionWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 컨트롤 자체에는 호버 델리게이트가 없어 Slate 호버 상태의 상승 에지로 판정한다.
	for (const TWeakObjectPtr<UWidget>& Weak : SoundControls)
	{
		const UWidget* Control = Weak.Get();
		if (!Control) continue;
		if (Control->IsVisible() && Control->GetIsEnabled() && Control->IsHovered())
		{
			bool bAlreadyHovered = false;
			HoveredSoundControls.Add(Weak, &bAlreadyHovered);
			if (!bAlreadyHovered)
				UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Moving")));
		}
		else
		{
			HoveredSoundControls.Remove(Weak);
		}
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

void UMetropiaOptionWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	HoveredSoundControls.Reset();
	Super::NativeOnMouseLeave(InMouseEvent);
}

FReply UMetropiaOptionWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		for (const TWeakObjectPtr<UWidget>& Weak : SoundControls)
		{
			const UWidget* Control = Weak.Get();
			if (Control && Control->IsVisible() && Control->GetIsEnabled() && Control->IsHovered())
			{
				UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Enter")));
				break;
			}
		}
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

UWidget* UMetropiaOptionWidget::FindOptionControl(FName WidgetName) const
{
	if (UWidget* Control = GetWidgetFromName(WidgetName))
		return Control;
	if (const UUserWidget* AdvancedWidget = Cast<UUserWidget>(GetWidgetFromName(TEXT("Widget_AdvancedGraphics"))))
		return AdvancedWidget->GetWidgetFromName(WidgetName);
	return nullptr;
}
