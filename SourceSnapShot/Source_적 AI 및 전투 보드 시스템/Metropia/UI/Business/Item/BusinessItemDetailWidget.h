/**
 * @class 아이템의 툴팁 전용 위젯입니다.
 * @authors 강성근
 */
 
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BusinessItemDetailWidget.generated.h"

class UBusinessIngredientWrapper;
class UBusinessItemWrapperBase;
class UMetropiaFoodDetailWidget;
class UImage;

UCLASS()
class METROPIA_API UBusinessItemDetailWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category="Business|Item")
	void SetItemWrapper(UBusinessItemWrapperBase* ItemWrapper);
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> BackgroundImage;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaFoodDetailWidget> ItemDetailContainer;
	
};
