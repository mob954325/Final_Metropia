#pragma once

#include "CoreMinimal.h"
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
	TObjectPtr<UTexture2D> Image_Ingredient;
};
