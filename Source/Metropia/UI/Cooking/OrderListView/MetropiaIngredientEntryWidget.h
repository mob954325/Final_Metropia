/*
* [261027] 재료 타입별 주문 재료 아이콘 배경 Brush 색상 적용
* @date 2026-10-27
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "MetropiaIngredientEntryWidget.generated.h"


/**
 * @details 재료 엔트리 위젯
 * @authors 강성근
 */
class UImage;
UCLASS()
class METROPIA_API UMetropiaIngredientEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

	
protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_IngredientIcon;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_IngredientIcon_BG;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Ingredients")
	TMap<EMeropiaCookingIngredientType, FLinearColor> IngredientBackgroundColors = {
		{ EMeropiaCookingIngredientType::None, FLinearColor::White },
		{ EMeropiaCookingIngredientType::Vegetable, FLinearColor(0.2f, 0.65f, 0.25f, 1.0f) },
		{ EMeropiaCookingIngredientType::Meat, FLinearColor(0.8f, 0.2f, 0.2f, 1.0f) },
		{ EMeropiaCookingIngredientType::Ectoplasm, FLinearColor(0.55f, 0.25f, 0.8f, 1.0f) }
	};
};
