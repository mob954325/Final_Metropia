/**
* @class : 경영 메인위젯 클래스입니다
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaRecipeCreateWidget.generated.h"

class UMetropiaRecipeResultWidget;
class UMetropiaKettleWidget;
class UMetropiaRecipeInventory;

UCLASS()
class METROPIA_API UMetropiaRecipeCreateWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	
protected:
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaRecipeInventory> WBP_Inventory;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaKettleWidget> WBP_Kettle;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaRecipeResultWidget> WBP_RecipeResult;
};
