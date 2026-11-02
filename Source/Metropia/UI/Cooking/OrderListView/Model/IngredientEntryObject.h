/*
* [261028] 아이템 GameplayTag와 공통 DataAsset으로 주문·소지 슬롯 배경색 통일
* @date 2026-10-28
*/

/*
* [261027] 재료 타입별 주문 재료 아이콘 배경 Brush 색상 적용
* @date 2026-10-27
*/

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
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
	FGameplayTag ItemType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView|Ingredients")
	TObjectPtr<UTexture2D> Image_Ingredient;
};
