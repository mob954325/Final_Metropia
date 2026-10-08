/**
* @class 레시피 제작 결과UI 클래스입니다
* @brief 
* @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "../../Data/KettleIngredientEntry.h"

#include "MetropiaRecipeResultWidget.generated.h"

class UMetropiaKettleWidget;
class UMetropiaParameterGuageContainer;
class UTextBlock;
class UMetropiaFoodDetailWidget;

UCLASS()
class METROPIA_API UMetropiaRecipeResultWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Values")
	float MaxTaste = 100;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Values")
	float MaxNutrient = 100;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Values")
	float MaxInfluence = 300;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaKettleWidget> KettleWidget;
	
public:
	virtual void NativeDestruct() override;
	
	UFUNCTION(BlueprintCallable)
	void UpdateParameters(const TArray<FKettleIngredientEntry>& KettleIngredientEntries);
	
	// 이상한음식 전용 계산
	UFUNCTION(BlueprintCallable)
	void UpdateStrangeParameters(const TArray<FKettleIngredientEntry>& KettleIngredientEntries);

	UFUNCTION(BlueprintCallable)
	void SetKettleWidget(UMetropiaKettleWidget* InKettleWidget);

	UFUNCTION(BlueprintCallable)
	void UpdateFoodResult();
	
protected:
	// 위젯 컴포넌트들
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaFoodDetailWidget> WBP_FoodDetailContainer;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaParameterGuageContainer> WBP_ParameterContainer;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> CurrentValueText;

private:
	UFUNCTION()
	void HandleKettleUpdated(const TArray<FKettleIngredientEntry>& KettleIngredientEntries);

	void ApplyParameters(const TArray<FKettleIngredientEntry>& KettleIngredientEntries, float TasteScale, float NutrientScale);
};
