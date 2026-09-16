#include "MetropiaCookingResultWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UMetropiaCookingResultWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (IsValid(ExitButton))
	{
		ExitButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleExitButtonClicked);
	}
}

void UMetropiaCookingResultWidget::HandleExitButtonClicked()
{
	RemoveFromParent();
	
	if (APlayerController* pc = GetOwningPlayer())
	{
		pc->SetInputMode(FInputModeGameOnly());
		pc->bShowMouseCursor = true;
	}
}

void UMetropiaCookingResultWidget::Show()
{
	if (!IsValid(RiseAnimation))
	{
		return;
	}	
	
	PlayAnimation(RiseAnimation);
}

void UMetropiaCookingResultWidget::SetSuccessCount(int32 value)
{
	if (!IsValid(SuccessCountText))
	{
		return;
	}
	SuccessCountText->SetText(
		FText::Format(
			NSLOCTEXT(
				"CookingResult",
				"SuccessCountFormat",
				"성공한 주문 : {0}"),
			FText::AsNumber(value)));
}

void UMetropiaCookingResultWidget::SetFailCount(int32 value)
{
	if (!IsValid(FailCountText))
	{
		return;
	}
	FailCountText->SetText(
		FText::Format(
			NSLOCTEXT(
				"CookingResult",
				"FailCountFormat",
				"실패한 주문 : {0}"),
			FText::AsNumber(value)));
}

void UMetropiaCookingResultWidget::SetTotalEarnMoney(int32 value)
{
	if (!IsValid(TotalEarnMoneyText))
	{
		return;
	}
	TotalEarnMoneyText->SetText(
		FText::Format(
			NSLOCTEXT(
				"CookingResult",
				"TotalEarnMoneyFormat",
				"매출 : {0}"),
			FText::AsNumber(value)));
}
