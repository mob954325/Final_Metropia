/*
* [261019] 매출 화폐 단위를 "원"에서 "냥"으로 변경
* [261021] 영업 종료 버튼 클릭 시 OnCookingExit 방송, 구독자가 있으면 게임 완료 위젯 표시를 구독자에게 위임
* @date 2026-10-21
*/

#include "MetropiaCookingResultWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/UI/IntroMenu/MetropiaDescriptorBaseWidget.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "Metropia/UI/Overlay/OptionMenu/MetropiaOptionButton.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UMetropiaCookingResultWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshSalesText();
	
	if (IsValid(ExitButton))
	{
		ExitButton->Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleExitButtonClicked);
	}
}

void UMetropiaCookingResultWidget::HandleExitButtonClicked()
{
	if (bExitHandled)
	{
		return;
	}
	bExitHandled = true;

	UWorld* World = GetWorld();
	AMeropiaCookingGameMode* GameMode = IsValid(World)
		? Cast<AMeropiaCookingGameMode>(World->GetAuthGameMode()) : nullptr;
	const bool bCompletedNow = IsValid(GameMode) && GameMode->TryCompleteGameAfterBusiness(); 
	const int32 TotalMoney = IsValid(GameMode) ? GameMode->GetMoney() : 0;

	RemoveFromParent();
	
	if (APlayerController* pc = GetOwningPlayer())
	{
		pc->SetInputMode(FInputModeGameOnly());
		pc->bShowMouseCursor = true;
	}

	// 구독자가 레벨을 이동시킬 수 있으므로 화면과 입력 정리 후 마지막에 알린다.
	// 구독자(영업 종료 연출)가 있으면 완료 위젯은 연출이 끝난 뒤 구독자가 표시한다.
	const bool bPresenterHandlesCompletion = OnCookingExit.IsBound();
	if (bCompletedNow && !bPresenterHandlesCompletion)
	{
		ShowGameCompletedWidget();
	}
	if (bCompletedNow)
	{
		OnGameCompleted.Broadcast(TotalMoney);
	}
	OnCookingExit.Broadcast(bCompletedNow, TotalMoney);
}

void UMetropiaCookingResultWidget::ShowGameCompletedWidget()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController() || !GameCompletedWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooking completion widget: local player or widget class is unavailable."));
		return;
	}

	UBaseWidget* BaseWidget = UMetropiaWidgetFunctionLibrary::GetBaseWidget(this);
	UCommonActivatableWidgetStack* MenuWidgetStack = IsValid(BaseWidget) ? BaseWidget->GetMenuWidgetStack() : nullptr;
	if (!IsValid(MenuWidgetStack))
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooking completion widget: menu widget stack is unavailable."));
		return;
	}

	UMetropiaDescriptorBaseWidget* CompletedWidget =
		MenuWidgetStack->AddWidget<UMetropiaDescriptorBaseWidget>(GameCompletedWidgetClass);
	if (!IsValid(CompletedWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooking completion widget: failed to add the description widget."));
		return;
	}

	// 설명 위젯이 표시된 동안 게임 조작을 막고 UI에 입력을 전달한다.
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(CompletedWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
}

void UMetropiaCookingResultWidget::Show()
{
	bExitHandled = false;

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
	TotalEarnMoney = value;
	RefreshSalesText();
}

void UMetropiaCookingResultWidget::SetItemSales(const TArray<FMetropiaCookingItemSales>& InItemSales)
{
	ItemSales = InItemSales;
	RefreshSalesText();
}

void UMetropiaCookingResultWidget::RefreshSalesText()
{
	RefreshItemSalesText(NormalKimbapSalesText, TEXT("kimbap_Normal"),
		NSLOCTEXT("CookingResult", "NormalKimbap", "기본 김밥"));
	RefreshItemSalesText(MeatKimbapSalesText, TEXT("kimbap_Meat"),
		NSLOCTEXT("CookingResult", "MeatKimbap", "고기 김밥"));
	RefreshItemSalesText(VegetableKimbapSalesText, TEXT("kimbap_Vegetable"),
		NSLOCTEXT("CookingResult", "VegetableKimbap", "야채 김밥"));
	RefreshItemSalesText(VegetableMeatKimbapSalesText, TEXT("kimbap_VegetableMeat"),
		NSLOCTEXT("CookingResult", "VegetableMeatKimbap", "고기 야채 김밥"));
	RefreshItemSalesText(EctoplasmKimbapSalesText, TEXT("kimbap_Ectoplasm"),
		NSLOCTEXT("CookingResult", "EctoplasmKimbap", "치즈 김밥"));
	RefreshItemSalesText(MeatEctoplasmKimbapSalesText, TEXT("kimbap_MeatEctoplasm"),
		NSLOCTEXT("CookingResult", "MeatEctoplasmKimbap", "고단백 김밥"));
 
	if (IsValid(TotalEarnMoneyText))
	{
		TotalEarnMoneyText->SetText(FText::Format(
			NSLOCTEXT("CookingResult", "FinalRevenueFormat", "최종 매출 : {0}냥"),
			FText::AsNumber(TotalEarnMoney)));
	}
}

void UMetropiaCookingResultWidget::RefreshItemSalesText(UTextBlock* Text, FName ItemId, const FText& DefaultName)
{
	if (!IsValid(Text))
	{
		return;
	}

	// 주문 목록의 순서가 바뀌어도 해당 김밥의 줄에 실적을 표시한다.
	const FMetropiaCookingItemSales* Sales = ItemSales.FindByPredicate(
		[ItemId](const FMetropiaCookingItemSales& Row) { return Row.ItemId == ItemId; });
	const FText Name = Sales && !Sales->DisplayName.IsEmpty() ? Sales->DisplayName : DefaultName;
	Text->SetText(FText::Format(
		NSLOCTEXT("CookingResult", "ItemSalesFormat", "{0} : {1}개 / {2}냥"),
		Name, FText::AsNumber(Sales ? Sales->SoldCount : 0),
		FText::AsNumber(Sales ? Sales->EarnedMoney : 0)));
}
