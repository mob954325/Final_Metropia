/*
* [261020] 손님 번호별 고정 주문 위젯 3개 동기화로 변경
* @date 2026-10-20
*/

/*
* [261020] 주문 목록 항목 클릭의 서빙 요청 핸들러 추가
* @date 2026-10-20
*/

/*
* [261016] 주문 아이템의 카탈로그 표시 이름을 조회하는 공용 함수 추가
* @date 2026-10-16
*/

/*
* [260923] 요리 메인 위젯 주문 목록의 프레젠터 컴포넌트 추가
* [260923] 손님 도착 델리게이트를 구독해 주문 모델 생성
* [260923] 손님 목록을 통한 델리게이트 해제 책임 제거
* [260923] 약한 손님 참조로 주문 항목을 추적하고 퇴장 시 제거
* [260923] 1초마다 손님의 남은 인내심 비율을 주문 모델에 반영
* @date 2026-09-23
* [260928] 아이템 클래스의 인벤토리 아이콘 조회 함수 추가
* @date 2026-09-28
* [261001] 손님 머리 위 주문 위젯(UCustomerOrderWidget)에서도 쓰도록 아이콘 조회 함수를 public으로 변경
* @date 2026-10-01
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Metropia/Actor/Cooking/MetropiaCookingOrderType.h"
#include "TimerManager.h"
#include "CookingOrderWidgetController.generated.h"

class UCookingMainWidget;
class UOrderEntryObject;
class UTexture2D;
class AMetropiaItemActor;
class AMetropiaCookingCustomerCharacter;

/** 주문 모델을 보관하고 손님 번호별 CookingMainWidget 고정 카드에 반영한다. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UCookingOrderWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	UCookingOrderWidgetController();

	void SetOrders(const TArray<UOrderEntryObject*>& InOrders);
	void AddOrder(UOrderEntryObject* Order);
	void RemoveOrder(UOrderEntryObject* Order);
	void ClearOrders();
	void RegisterCustomer(AMetropiaCookingCustomerCharacter* Customer);

	// 보관 중인 모델 내용이 바뀌었을 때 표시 중인 엔트리에도 다시 적용한다.
	void RefreshOrders();

	static UTexture2D* GetItemIcon(TSubclassOf<AMetropiaItemActor> ItemClass);
	static FText GetItemName(const UObject* WorldContextObject, TSubclassOf<AMetropiaItemActor> ItemClass);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleCustomerReachedTable(AMetropiaCookingCustomerCharacter* Customer, FMetropiaCookingOrderDef Order);

	UFUNCTION()
	void HandleCustomerLeavedTable(AMetropiaCookingCustomerCharacter* Customer, FMetropiaCookingOrderDef Order);
	void UpdateOrderStressValues();
	void HandleOrderClicked(UOrderEntryObject* OrderEntry);

	UCookingMainWidget* GetMainWidget() const;

	// HUD 생성 전에도 주문 모델이 GC되지 않도록 보관한다.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UOrderEntryObject>> OrderItems;

	TMap<TWeakObjectPtr<AMetropiaCookingCustomerCharacter>, TWeakObjectPtr<UOrderEntryObject>> CustomerOrders;

	FTimerHandle MainWidgetResolveTimer;
	FTimerHandle StressUpdateTimer;
};
