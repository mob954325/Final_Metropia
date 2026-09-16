/**
 * @class : 음식, 아이템 세부설명 위젯
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Metropia/UI/Business/Data/BusinessItemDataBase.h"
#include "MetropiaFoodDetailWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

UCLASS()
class METROPIA_API UMetropiaFoodDetailWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category="Business|Item")
	void SetIngredientData(const FBusinessIngredientData& IngredientData, UTexture2D* ItemIconTexture);

	UFUNCTION(BlueprintCallable, Category="Business|Item")
	void SetFoodData(const FBusinessFoodData& FoodData, UTexture2D* ItemIconTexture);

	UFUNCTION(BlueprintCallable, Category="Business|Item")
	void ClearData();

	void SetNameText(const FText& ItemName);
	void SetDescriptionText(const FText& Description);
	void SetImage(UTexture2D* ItemImage);
	void SetIconImageVisibility(bool bVisible);
	
protected:
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ResultNameText;
	
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> ResultIconImage;
	
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ResultDescriptionText;
};
