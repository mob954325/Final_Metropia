#pragma once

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