// Created By Gorange 2026

#include "MetropiaRecipeCreateWidget.h"

#include "Components/Button.h"
#include "Inventory/BusinessInventory.h"
#include "Kettle/MetropiaKettleWidget.h"
#include "Result/MetropiaRecipeResultWidget.h"
#include "../Cook/BusinessCookWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Input/CommonUIInputTypes.h"
#include "Metropia/GameInstance/SubSystem/MetropiaTutorialSubsystem.h"

TOptional<FUIInputConfig> UMetropiaRecipeCreateWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(
		ECommonInputMode::Menu,
		EMouseCaptureMode::NoCapture
	);
}

// 위젯에 변수 바인딩해주기
// TODO::구조가 의존결합이 매우 심함. 리팩토링때 구조 변경해야함
void UMetropiaRecipeCreateWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!IsValid(WBP_Kettle))
	{
		return;
	}
	WBP_Kettle->OnCurrentFoodUpdated.AddUniqueDynamic(this, &ThisClass::OnCurrentFoodUpdated);
	
	
	if (IsValid(WBP_Inventory))
	{
		WBP_Inventory->SetKettleWidget(WBP_Kettle);
	}
	
	if (IsValid(WBP_RecipeResult))
	{
		WBP_RecipeResult->SetKettleWidget(WBP_Kettle);
	}
	
	// 케틀위젯 Cook버튼에 위젯생성 바인딩
	if (IsValid(CookWidgetClass))
	{
		WBP_Kettle->CookButton->OnClicked.AddUniqueDynamic(this, &UMetropiaRecipeCreateWidget::CreateCookWidget);
	}
	
	RefreshInventoryItems();
}

void UMetropiaRecipeCreateWidget::NativeDestruct()
{
	if (IsValid(WBP_Kettle))
		WBP_Kettle->OnCurrentFoodUpdated.RemoveDynamic(this, &ThisClass::OnCurrentFoodUpdated);
	
	Super::NativeDestruct();
}

bool UMetropiaRecipeCreateWidget::NativeOnHandleBackAction()
{
	DeactivateWidget();
	return true;
}

void UMetropiaRecipeCreateWidget::OnCurrentFoodUpdated_Implementation()
{
}

// 쿠킹 미니게임 팝업 생성
void UMetropiaRecipeCreateWidget::CreateCookWidget()
{
	if (IsValid(CookWidgetClass) && WidgetStack)
	{
		if (UBusinessCookWidget* widget = WidgetStack->AddWidget<UBusinessCookWidget>(CookWidgetClass))
		{
			widget->OnCookCompletedSignature.AddUniqueDynamic(this, &UMetropiaRecipeCreateWidget::CookComplete);
			widget->SetFoodName(WBP_Kettle->GetCurrentFoodData().Name);
		}
	}
}

// 요리 미니게임 완료시
void UMetropiaRecipeCreateWidget::CookComplete(bool IsSucceed)
{
	WBP_Kettle->AddFood(IsSucceed);
	OnCookCompleted();
}

void UMetropiaRecipeCreateWidget::OnCookCompleted_Implementation()
{
}

FName UMetropiaRecipeCreateWidget::GetCurrentFoodName()
{
	if (!IsValid(WBP_Kettle))
		return NAME_None;
	
	return WBP_Kettle->GetCurrentFoodRowName();
}

// 인벤토리 초기화코드
void UMetropiaRecipeCreateWidget::RefreshInventoryItems()
{
	if (!IsValid(WBP_Inventory))
	{
		return;
	}

	WBP_Inventory->RefreshIngredientItemsFromStoreComponent();
}
