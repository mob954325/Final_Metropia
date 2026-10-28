/*
* [261019] 매출 화폐 단위를 "원"에서 "냥"으로 변경
* [261021] 매출 화폐 단위를 "냥" 제거
* [261021] 영업 종료 버튼 클릭 시 OnCookingExit 방송, 구독자가 있으면 게임 완료 위젯 표시를 구독자에게 위임
* [261022] 하단 주문 건수와 전체 매출은 라벨과 분리된 숫자만 갱신
* [261022] 김밥별 이름·수량·실제 판매총액을 개별 텍스트에 표시
* [261022] 게임 완료 위젯은 종료 버튼이 아니라 완료 연출 종료 후 스포너가 ShowGameCompletedWidget으로 표시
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
	// 게임 완료 연출은 구독자(스포너)가 완료 확정 후 상호작용 시점에 재생한다.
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
	SuccessCountText->SetText(FText::AsNumber(value));
}

void UMetropiaCookingResultWidget::SetFailCount(int32 value)
{
	if (!IsValid(FailCountText))
	{
		return;
	}
	FailCountText->SetText(FText::AsNumber(value));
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
	RefreshItemSalesText(Normal_NameText, Normal_CountText, Normal_IncomeText, TEXT("kimbap_Normal"),
		NSLOCTEXT("CookingResult", "NormalKimbap", "기본 김밥"));
	RefreshItemSalesText(Meat_NameText, Meat_CountText, Meat_IncomeText, TEXT("kimbap_Meat"),
		NSLOCTEXT("CookingResult", "MeatKimbap", "고기 김밥"));
	RefreshItemSalesText(Vegetable_NameText, Vegetable_CountText, Vegetable_IncomeText, TEXT("kimbap_Vegetable"),
		NSLOCTEXT("CookingResult", "VegetableKimbap", "야채 김밥"));
	RefreshItemSalesText(VegetableMeat_NameText, VegetableMeat_CountText, VegetableMeat_IncomeText, TEXT("kimbap_VegetableMeat"),
		NSLOCTEXT("CookingResult", "VegetableMeatKimbap", "고기 야채 김밥"));
	RefreshItemSalesText(Ectoplasm_NameText, Ectoplasm_CountText, Ectoplasm_IncomeText, TEXT("kimbap_Ectoplasm"),
		NSLOCTEXT("CookingResult", "EctoplasmKimbap", "치즈 김밥"));
	RefreshItemSalesText(MeatEctoplasm_NameText, MeatEctoplasm_CountText, MeatEctoplasm_IncomeText, TEXT("kimbap_MeatEctoplasm"),
		NSLOCTEXT("CookingResult", "MeatEctoplasmKimbap", "고단백 김밥"));
 
	if (IsValid(TotalEarnMoneyText))
	{
		TotalEarnMoneyText->SetText(FText::AsNumber(TotalEarnMoney));
	}
}

void UMetropiaCookingResultWidget::RefreshItemSalesText(
	UTextBlock* NameText, UTextBlock* CountText, UTextBlock* IncomeText,
	FName ItemId, const FText& DefaultName)
{
	// 주문 목록의 순서가 바뀌어도 해당 김밥의 줄에 실적을 표시한다.
	const FMetropiaCookingItemSales* Sales = ItemSales.FindByPredicate(
		[ItemId](const FMetropiaCookingItemSales& Row) { return Row.ItemId == ItemId; });
	const FText Name = Sales && !Sales->DisplayName.IsEmpty() ? Sales->DisplayName : DefaultName;
	if (IsValid(NameText))
	{
		NameText->SetText(Name);
	}
	if (IsValid(CountText))
	{
		CountText->SetText(FText::Format(
			NSLOCTEXT("CookingResult", "ItemCountFormat", "x{0}"),
			FText::AsNumber(Sales ? Sales->SoldCount : 0)));
	}
	if (IsValid(IncomeText))
	{
		// 현재 단가로 재계산하지 않고 이 김밥의 실제 누적 판매액을 사용한다.
		IncomeText->SetText(FText::AsNumber(Sales ? Sales->EarnedMoney : 0));
	}
}
