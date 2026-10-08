/*
* [260928] 주문 목록에 표시할 레시피 재료 목록 추가
* @date 2026-09-28
* [261005] 주문 가능 여부 판정에 쓰는 필요 재고 목록 추가
* @date 2026-10-05
*/

#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "MetropiaCookingOrderType.generated.h"

class AMetropiaItemActor;
/**
 * @brief 손님이 주문할 내용 구조체 ( 음식 아이디, 점수, 대기시간, 뽑힐 확률) 
 * @author 이성호
 */
USTRUCT(BlueprintType)
struct FMetropiaCookingOrderDef
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Order")
	TSubclassOf<AMetropiaItemActor> ItemActor;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Order", meta=(ClampMin="0"))
	int32 Score; // 얻는 점수
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Order", meta=(ClampMin="1.0"))
	float PatientSecond = 30.f; // 대기 시간
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Order", meta=(ClampMin="0"))
	float PickRate = 1.f; // 뽑일 확률 ( 가중치 )

	// 주문 목록 UI에 아이콘으로 표시할 레시피 재료. 조합 판정은 도마가 따로 한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Order")
	TArray<TSubclassOf<AMetropiaItemActor>> Ingredients;

	// 이 주문을 만들려면 필요한 재고(재료 타입 -> 개수). 비어 있으면 재고와 무관하게 언제든 주문 가능하다(충무김밥).
	// 스포너가 손님에게 주문을 배정할 때 UMeropiaCookingIngredientStockSubsystem 재고와 비교한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Order")
	TMap<EMeropiaCookingIngredientType, int32> RequiredStock;
};

// 영업 한 회차의 김밥별 판매 실적이다.
USTRUCT(BlueprintType)
struct FMetropiaCookingItemSales
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result")
	FName ItemId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result")
	int32 SoldCount = 0;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result")
	int32 EarnedMoney = 0;
};

UENUM(BlueprintType)
enum class EMetropiaCookingCustomerState : uint8
{
	MovingToTable,  // 스폰 직후. 판매대로 이동 중. 주문 위젯 숨김, 인내심 미시작
	Waiting,        // 자리 도착. 주문 표시 + 인내심 카운트다운. 이 상태에서만 요리를 받는다
	Served,         // 주문 충족. 인내심 정지. 서빙 딜레이 대기 중
	Leaving         // 자리 해제 완료. HomePoint로 복귀 중. 도착하면 소멸
};

/**
 * @brief 손님이 주문 결과에 반응해 머리 위에 띄우는 감정 아이콘 종류
 */
UENUM(BlueprintType)
enum class EMetropiaCookingEmote : uint8
{
	Happy,      // 주문과 일치하는 음식을 받음
	Sweat,      // 주문과 다른 음식을 받음
	Angry       // 인내심 소진
};