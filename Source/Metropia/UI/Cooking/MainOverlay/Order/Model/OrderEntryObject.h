/*
* [261020] 주문 모델에 손님 테이블 표시 번호 추가
* @date 2026-10-20
*/

/*
* [261016] 주문 엔트리에 표시할 요리 이름을 모델에 추가
* @date 2026-10-16
*/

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
	int32 CustomerNumber = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView")
	TObjectPtr<UTexture2D> Image_Food;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView")
	FText FoodName;
	
	// 0~1 사이의 정규화된 값을 받는다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView")
	float StressValue;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView")
	TArray<TObjectPtr<UIngredientEntryObject>> Model_Ingredients;
};
