/*
* [260923] 요리 메인 위젯 주문 목록의 프레젠터 컴포넌트 추가
* [260923] 손님 도착 델리게이트를 구독해 주문 모델 생성
* [260923] 손님 목록을 통한 델리게이트 해제 책임 제거
* [260923] 약한 손님 참조로 주문 항목을 추적하고 퇴장 시 제거
* [260923] 1초마다 손님의 남은 인내심 비율을 주문 모델에 반영
* @date 2026-09-23
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Metropia/Actor/Cooking/MetropiaCookingOrderType.h"
#include "TimerManager.h"
#include "CookingOrderWidgetController.generated.h"

class UCommonListView;
class UOrderEntryObject;
class AMetropiaCookingCustomerCharacter;

/** 주문 모델 목록을 보관하고 CookingMainWidget의 CommonListView_Orders에 반영한다. */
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

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleCustomerReachedTable(AMetropiaCookingCustomerCharacter* Customer, FMetropiaCookingOrderDef Order);

	UFUNCTION()
	void HandleCustomerLeavedTable(AMetropiaCookingCustomerCharacter* Customer, FMetropiaCookingOrderDef Order);
	void UpdateOrderStressValues();

	UCommonListView* GetOrdersListView() const;

	// HUD 생성 전에도 주문 모델이 GC되지 않도록 보관한다.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UOrderEntryObject>> OrderItems;

	TMap<TWeakObjectPtr<AMetropiaCookingCustomerCharacter>, TWeakObjectPtr<UOrderEntryObject>> CustomerOrders;

	FTimerHandle MainWidgetResolveTimer;
	FTimerHandle StressUpdateTimer;
};
