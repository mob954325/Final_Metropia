/*
* [261023] 종료 버튼은 메뉴 스택의 확인창을 거친 뒤 확인 시에만 게임 종료
* @date 2026-10-23
* [260922] 시퀀스 종료·크레딧·게임 종료 핸들러 구현
* [260922] 타이틀 설정 버튼이 옵션 위젯을 메뉴 스택에 표시하도록 구현
* [260922] 옵션 위젯 표시를 UMetropiaOptionWidgetController::ShowOptionWidget으로 위임
* [260921] 타이틀 버튼 입력과 시퀀스 재생을 담당하는 인트로 전용 컨트롤러 구현
* [261002] 타이틀 옵션 위젯의 로비·종료 버튼을 Collapsed 대신 Hidden으로 숨겨 레이아웃 공간 유지
* @date 2026-09-22
* @date 2026-10-02
*/

#include "MetropiaIntroButtonController.h"

#include "Components/Button.h"
#include "Kismet/KismetSystemLibrary.h"
#include "LevelSequencePlayer.h"
#include "LevelSequenceActor.h"       // 180번줄 incomplete type 템플릿 인스턴스화 문제 해결용 include (260922 : 이성호)
#include "CommonActivatableWidget.h"  // 277번줄 위와 동일.
#include "Metropia/Components/UI/Common/MetropiaOptionWidgetController.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/Intro/MetropiaIntroPlayerController.h"
#include "Metropia/UI/Common/Option/MetropiaOptionWidget.h"
#include "Metropia/UI/Common/SystemDialog/MetropiaSystemDialogWidget.h"
#include "Metropia/UI/IntroMenu/MetropiaDescriptorBaseWidget.h"
#include "Metropia/UI/IntroMenu/MetropiaTitleButtonsWidget.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

UMetropiaIntroButtonController::UMetropiaIntroButtonController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaIntroButtonController::Initialize(
	UMetropiaTitleButtonsWidget* InTitleButtonsWidget,
	UButton* InStartButton,
	UButton* InSettingButton,
	UButton* InCreditButton,
	UButton* InExitButton)
{
	UnbindButtons();

	TitleButtonsWidget = InTitleButtonsWidget;
	StartButton = InStartButton;
	SettingButton = InSettingButton;
	CreditButton = InCreditButton;
	ExitButton = InExitButton;

	BindButtons();
}

AMetropiaIntroPlayerController* UMetropiaIntroButtonController::GetIntroPlayerController() const
{
	return Cast<AMetropiaIntroPlayerController>(GetOwner());
}

void UMetropiaIntroButtonController::BindButtons()
{
	// WeakPtr이니 하나하나 확인해야한다.
	if (UButton* Button = StartButton.Get())
	{
		Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleStartButtonClicked);
	}

	if (UButton* Button = SettingButton.Get())
	{
		Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSettingButtonClicked);
	}

	if (UButton* Button = CreditButton.Get())
	{
		Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCreditButtonClicked);
	}

	if (UButton* Button = ExitButton.Get())
	{
		Button->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleExitButtonClicked);
	}
}

void UMetropiaIntroButtonController::UnbindButtons()
{
	// WeakPtr이니 하나하나 확인해야한다.
	if (UButton* Button = StartButton.Get())
	{
		Button->OnHovered.RemoveDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleStartButtonClicked);
	}

	if (UButton* Button = SettingButton.Get())
	{
		Button->OnHovered.RemoveDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleSettingButtonClicked);
	}

	if (UButton* Button = CreditButton.Get())
	{
		Button->OnHovered.RemoveDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleCreditButtonClicked);
	}

	if (UButton* Button = ExitButton.Get())
	{
		Button->OnHovered.RemoveDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleExitButtonClicked);
	}
}

void UMetropiaIntroButtonController::HandleButtonHovered()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Moving")));
}

void UMetropiaIntroButtonController::HandleButtonClicked()
{
	UMetropiaSoundFunctionLibrary::PlayUISound(this, FName(TEXT("UI_Menu_Enter")));
}

void UMetropiaIntroButtonController::HandleSequencePlayerFinished()
{
	if (ULevelSequencePlayer* FinishedSequencePlayer = SequencePlayer.Get())
	{
		FinishedSequencePlayer->OnFinished.RemoveDynamic(this, &ThisClass::HandleSequencePlayerFinished);
	}

	UBaseWidget* BaseWidget = UMetropiaWidgetFunctionLibrary::GetBaseWidget(this);
	if (!IsValid(BaseWidget))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleSequencePlayerFinished:: BaseWidget이 유효하지 않습니다."));
		return;
	}

	UCommonActivatableWidgetStack* MenuWidgetStack = BaseWidget->GetMenuWidgetStack();
	if (!IsValid(MenuWidgetStack))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleSequencePlayerFinished:: MenuWidgetStack이 유효하지 않습니다."));
		return;
	}

	if (!DescriptorWidget)
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleSequencePlayerFinished:: DescriptorWidget 클래스가 지정되지 않았습니다."));
		return;
	}

	MenuWidgetStack->AddWidget<UMetropiaDescriptorBaseWidget>(DescriptorWidget);
}

void UMetropiaIntroButtonController::HandleStartButtonClicked()
{
	if (ULevelSequencePlayer* PreviousSequencePlayer = SequencePlayer.Get())
	{
		PreviousSequencePlayer->OnFinished.RemoveDynamic(this, &ThisClass::HandleSequencePlayerFinished);
	}

	
	AMetropiaIntroPlayerController* IntroPlayerController = GetIntroPlayerController();
	if (!IsValid(IntroPlayerController) || !IntroPlayerController->CreateNewPlaySequencePlayer())
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleStartButtonClicked:: 시퀀스 플레이어를 생성하지 못했습니다."));
		return;
	}

	SequencePlayer = IntroPlayerController->GetNewPlaySequencePlayer();
	SequenceActor = IntroPlayerController->GetNewPlaySequenceActor();

	ULevelSequencePlayer* NewSequencePlayer = SequencePlayer.Get();
	if (!IsValid(NewSequencePlayer))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleStartButtonClicked:: 생성된 시퀀스 플레이어가 유효하지 않습니다."));
		return;
	}

	// 피니쉬 바인딩
	NewSequencePlayer->OnFinished.RemoveDynamic(this, &ThisClass::HandleSequencePlayerFinished);
	NewSequencePlayer->OnFinished.AddUniqueDynamic(this, &ThisClass::HandleSequencePlayerFinished);

	// 뷰 제거
	if (UMetropiaTitleButtonsWidget* View = TitleButtonsWidget.Get())
	{
		View->SetIsEnabled(false);
	}

	NewSequencePlayer->Play();
}

void UMetropiaIntroButtonController::HandleSettingButtonClicked()
{
	UMetropiaOptionWidgetController* OptionWidgetController = UMetropiaWidgetFunctionLibrary::GetOptionWidgetControllerComponent(this);
	if (!OptionWidgetController)
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleSettingButtonClicked:: OptionWidgetController가 유효하지 않습니다."));
		return;
	}

	// 타이틀 화면에서는 로비·종료 버튼을 쓸 일이 없으므로 숨긴다.
	// Collapsed는 레이아웃 공간까지 없애므로, 자리를 유지하는 Hidden을 쓴다.
	if (UMetropiaOptionWidget* OptionWidgetInstance = OptionWidgetController->ShowOptionWidget())
	{
		OptionWidgetInstance->SetLobbyButtonVisibility(ESlateVisibility::Hidden);
		OptionWidgetInstance->SetExitButtonVisibility(ESlateVisibility::Hidden);
	}
}

void UMetropiaIntroButtonController::HandleCreditButtonClicked()
{
	UBaseWidget* BaseWidget = UMetropiaWidgetFunctionLibrary::GetBaseWidget(this);
	if (!IsValid(BaseWidget))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleCreditButtonClicked:: BaseWidget이 유효하지 않습니다."));
		return;
	}

	UCommonActivatableWidgetStack* MenuWidgetStack = BaseWidget->GetMenuWidgetStack();
	if (!IsValid(MenuWidgetStack))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleCreditButtonClicked:: MenuWidgetStack이 유효하지 않습니다."));
		return;
	}

	if (!CreditWidget)
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this,
			TEXT("HandleCreditButtonClicked:: CreditWidget 클래스가 지정되지 않았습니다."));
		return;
	}

	if (UCommonActivatableWidget* ActiveWidget = MenuWidgetStack->GetActiveWidget())
	{
		if (ActiveWidget->IsA(CreditWidget))
		{
			ActiveWidget->ActivateWidget();
			return;
		}
	}

	MenuWidgetStack->AddWidget<UCommonActivatableWidget>(CreditWidget);
}

void UMetropiaIntroButtonController::HandleExitButtonClicked()
{
	if (ExitDialog.IsValid() && ExitDialog->IsActivated())
	{
		return;
	}

	if (UBaseWidget* BaseWidget = UMetropiaWidgetFunctionLibrary::GetBaseWidget(this))
	{
		ExitDialog = BaseWidget->ShowSystemDialog(BaseWidget->GetMenuWidgetStack(),
			NSLOCTEXT("SystemDialog", "ConfirmExit", "게임을 종료하시겠습니까?"),
			FSimpleDelegate::CreateWeakLambda(this, [this]()
			{
				UKismetSystemLibrary::QuitGame(GetWorld(), GetIntroPlayerController(), EQuitPreference::Type::Quit, false);
			}));
	}
}
