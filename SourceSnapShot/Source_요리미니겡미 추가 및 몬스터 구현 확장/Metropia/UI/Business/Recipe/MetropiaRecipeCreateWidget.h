/**
* @class : 경영 메인위젯 클래스입니다
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Input/UIActionBindingHandle.h"
#include "Kettle/MetropiaKettleWidget.h"
#include "MetropiaRecipeCreateWidget.generated.h"

class UCommonActivatableWidgetStack;
class UCommonGenericInputActionDataTable;
class UBusinessCookWidget;
class UMetropiaRecipeResultWidget;
class UMetropiaKettleWidget;
class UBusinessInventory;

UCLASS()
class METROPIA_API UMetropiaRecipeCreateWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	UFUNCTION(BlueprintCallable, Category = "Recipe|Inventory")
	void RefreshInventoryItems();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual bool NativeOnHandleBackAction() override;
	
	UFUNCTION(BlueprintNativeEvent)
	void OnCurrentFoodUpdated();

	UFUNCTION(BlueprintNativeEvent)
	void OnCookCompleted();
	
	UFUNCTION(BlueprintPure)
	FName GetCurrentFoodName();
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UBusinessInventory> WBP_Inventory;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaKettleWidget> WBP_Kettle;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaRecipeResultWidget> WBP_RecipeResult;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCommonActivatableWidgetStack> WidgetStack;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UBusinessCookWidget> CookWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName PumpkinRowName = TEXT("food_002");
	
private:
	UFUNCTION()
	void CreateCookWidget();
	
	UFUNCTION()
	void CookComplete(bool IsSucceed);
};
