/*
* [261021] 양쪽 주문 위젯을 동일 손님으로 연결하기 위한 약한 참조 추가
* @date 2026-10-21
*/

/*
* [261021] 주문 카드 퇴장 애니메이션 선택용 서빙 성공 여부 추가
* @date 2026-10-21
*/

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
class AMetropiaCookingCustomerCharacter;
/**
 * @details 주문리스트용 모델 오브젝트입니다
 * @authors 강성근
 */
UCLASS()
class METROPIA_API UOrderEntryObject : public UObject
{
	GENERATED_BODY()
	
public:
	UPROPERTY(Transient)
	TWeakObjectPtr<AMetropiaCookingCustomerCharacter> Customer;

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

	// 손님이 테이블을 떠날 때 기록한다. true면 Exit_Success, false면 Exit_Fail로 퇴장한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|UI|Cooking|OrderListView")
	bool bServeSucceeded = false;
};
