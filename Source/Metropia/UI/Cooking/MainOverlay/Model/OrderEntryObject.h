#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "OrderEntryObject.generated.h"

class UIngredientEntryObject;
/**
 * @details 주문리스트용 모델 오브젝트입니다
 * @authors 강성근
 */
UCLASS()
class METROPIA_API UOrderEntryObject : public UObject
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView")
	TObjectPtr<UTexture2D> Image_Food;
	
	// 0~1 사이의 정규화된 값을 받는다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView")
	float StressValue;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView")
	TArray<TObjectPtr<UIngredientEntryObject>> Model_Ingredients;
};
