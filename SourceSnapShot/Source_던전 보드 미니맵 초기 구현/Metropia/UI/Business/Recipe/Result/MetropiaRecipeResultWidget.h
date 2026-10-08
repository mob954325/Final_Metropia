/**
* @class 레시피 제작 결과UI 클래스입니다
* @brief 
* @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaRecipeResultWidget.generated.h"

class UMetropiaParameterGuageContainer;
class UTextBlock;
class UMetropiaFoodDetailWidget;

UCLASS()
class METROPIA_API UMetropiaRecipeResultWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	// 위젯 컴포넌트들
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaFoodDetailWidget> WBP_FoodDetailContainer;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaParameterGuageContainer> WBP_ParameterContainer;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> CurrentValueText;
};