/*
* [261023] 확인 및 취소 콜백을 기존 버튼 클릭에 바인딩하고 응답 후 팝업 닫기
* [261023] 키보드 포커스 및 ESC 취소, Enter 확인 입력 처리 추가
* [261023] 시스템 대화상자의 버튼 영역 Visibility와 메시지 텍스트 설정 구현
* @date 2026-10-23
*/

#include "MetropiaSystemDialogWidget.h"

#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Metropia/UI/Overlay/OptionMenu/MetropiaOptionButton.h"

void UMetropiaSystemDialogWidget::NativeOnInitialized()
{
	// CommonUI가 뒤로가기 액션을 등록하기 전에 설정한다.
	bIsBackHandler = true;
	SetIsFocusable(true);
	Super::NativeOnInitialized();

	if (WBP_Button_Confirm && WBP_Button_Confirm->Button)
	{
		WBP_Button_Confirm->Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleConfirmed);
	}
	if (WBP_Button_Cancel && WBP_Button_Cancel->Button)
	{
		WBP_Button_Cancel->Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCancelled);
	}
}

void UMetropiaSystemDialogWidget::ConfigureDialog(const FText& InText, FSimpleDelegate InConfirmed, FSimpleDelegate InCancelled)
{
	bResponseHandled = false;
	ConfirmedCallback = MoveTemp(InConfirmed);
	CancelledCallback = MoveTemp(InCancelled);
	SetMessageText(InText);
	SetConfirmVisibility(ESlateVisibility::Visible);
	SetCancelVisibility(ESlateVisibility::Visible);
}

void UMetropiaSystemDialogWidget::NativeOnDeactivated()
{
	// 스택의 풀에서 다시 사용될 때 이전 호출자의 콜백이 남지 않게 한다.
	ConfirmedCallback.Unbind();
	CancelledCallback.Unbind();
	Super::NativeOnDeactivated();
}

void UMetropiaSystemDialogWidget::HandleConfirmed()
{
	ResolveDialog(true);
}

void UMetropiaSystemDialogWidget::HandleCancelled()
{
	ResolveDialog(false);
}

void UMetropiaSystemDialogWidget::ResolveDialog(bool bConfirmed)
{
	if (bResponseHandled || !IsActivated())
	{
		return;
	}
	bResponseHandled = true;
	FSimpleDelegate Callback = bConfirmed ? ConfirmedCallback : CancelledCallback;
	DeactivateWidget();
	Callback.ExecuteIfBound();
}

void UMetropiaSystemDialogWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	if (GetOwningPlayer())
	{
		SetUserFocus(GetOwningPlayer());
	}
}

UWidget* UMetropiaSystemDialogWidget::NativeGetDesiredFocusTarget() const
{
	return const_cast<UMetropiaSystemDialogWidget*>(this);
}

FReply UMetropiaSystemDialogWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (IsActivated())
	{
		const FKey Key = InKeyEvent.GetKey();
		if (Key == EKeys::Escape || Key == EKeys::Enter)
		{
			// 자식 버튼의 기본 Enter 처리와 키 반복 입력을 함께 차단한다.
			if (!InKeyEvent.IsRepeat())
			{
				if (Key == EKeys::Escape)
				{
					ClickDialogButton(WBP_Button_Cancel, SizeBox_Cancel);
				}
				else
				{
					ClickDialogButton(WBP_Button_Confirm, SizeBox_Confirm);
				}
			}
			return FReply::Handled();
		}
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

bool UMetropiaSystemDialogWidget::NativeOnHandleBackAction()
{
	if (!IsActivated())
	{
		return false;
	}

	ClickDialogButton(WBP_Button_Cancel, SizeBox_Cancel);
	// 기본 뒤로가기의 자동 닫기 대신 취소 버튼에 연결된 처리를 따른다.
	return true;
}

void UMetropiaSystemDialogWidget::ClickDialogButton(UMetropiaOptionButton* InButton, USizeBox* InButtonArea)
{
	if (!IsVisible() || !GetIsEnabled() || !IsValid(InButtonArea) || !IsValid(InButton))
	{
		return;
	}

	if (!InButtonArea->IsVisible() || !InButtonArea->GetIsEnabled()
		|| !InButton->IsVisible() || !InButton->GetIsEnabled())
	{
		return;
	}

	UButton* Button = InButton->Button;
	if (IsValid(Button) && Button->IsVisible() && Button->GetIsEnabled())
	{
		Button->OnClicked.Broadcast();
	}
}

void UMetropiaSystemDialogWidget::SetConfirmVisibility(ESlateVisibility InVisibility)
{
	if (SizeBox_Confirm)
	{
		SizeBox_Confirm->SetVisibility(InVisibility);
	}
}

void UMetropiaSystemDialogWidget::SetCancelVisibility(ESlateVisibility InVisibility)
{
	if (SizeBox_Cancel)
	{
		SizeBox_Cancel->SetVisibility(InVisibility);
	}
}

void UMetropiaSystemDialogWidget::SetMessageText(const FText& InText)
{
	if (MessageText)
	{
		MessageText->SetText(InText);
	}
}
