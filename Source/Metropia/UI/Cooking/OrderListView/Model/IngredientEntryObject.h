/*
* [261027] 재료 타입별 주문 재료 아이콘 배경 Brush 색상 적용
* @date 2026-10-27
*/

#pragma once

#include "CoreMinimal.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "UObject/Object.h"
#include "IngredientEntryObject.generated.h"

/**
 * @details 재료 모델클래스입니다
 * @authors 강성근
 */
UCLASS()
class METROPIA_API UIngredientEntryObject : public UObject
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView|Ingredients")
	EMeropiaCookingIngredientType IngredientType = EMeropiaCookingIngredientType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView|Ingredients")
	TObjectPtr<UTexture2D> Image_Ingredient;
};
