/*
* [261030] 서빙 딜레이 기본값을 1초에서 0.3초로 줄임(식사 애님 제거, 바로 반응)
* @date 2026-10-30
*/

/*
* [261020] 스포너의 테이블 배열 순서로 부여한 손님 표시 번호 보관
* @date 2026-10-20
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MeropiaCookingCustomerTableActor.generated.h"

class UArrowComponent;
class AMetropiaCookingCustomerCharacter;
class UWidgetComponent;
class UCookingMoneyGainPopupWidget;
class USplineComponent;
class UBillboardComponent;

/**
 * @brief 요리 레벨의 손님 테이블. 던져서 도착한 완성 음식을 받아 서빙 처리한다.
 * @author 이성호
 * @details 완성 음식이면 수락하고, 서빙 딜레이 후 현재 손님의 주문과 비교한다.
 *          일치하면 1점을 주고, 일치하지 않으면 아이템만 소비되고 점수는 오르지 않는다.
 *          
 *          [20260914]
 *          손님은 CustomerWaitSplineComponent의 Point에 위치하게되며 해당 인덱스는 NextWaitSplinePointIndex로 수동으로 관리하고 있다.
 *          손님이 테이블 이탈 시 DecreaseNextIndex를 호출하여 인덱스를 줄이고 스폰 시 IncreaseNextIndex를 호출하여 인덱스를 증가시킨다.
 *          
 *          DespawnAll 호출 시 ClearCustomer과 ClearWaitIndex로 선두에 있던 손님 정보와 인덱스를 초기화한다.
 *          
 *          [20260916]
 *          대기 줄을 분리하고 테이블은 손님을 대기시키고 주문을 받는다.
 *          
 *          [20260921]
 *          인터렉션 가능하단 하이라이트 추가
 */
UCLASS()
class METROPIA_API AMeropiaCookingCustomerTableActor : public AActor, public IMeropiaCookingItemReceiverInterface/*, public IMetropiaWorldInteractableInterface*/
{
	GENERATED_BODY()

public:
	AMeropiaCookingCustomerTableActor();

	UFUNCTION(BlueprintPure, Category="Cooking|CustomerTable")
	int32 GetCustomerNumber() const { return CustomerNumber; }

	void SetCustomerNumber(int32 InCustomerNumber) { CustomerNumber = FMath::Max(0, InCustomerNumber); }

	// 순수 판정만 수행한다(태그 매칭). 테스트에서 직접 호출 가능하도록 public.
	UFUNCTION(BlueprintCallable, Category="Cooking|CustomerTable")
	bool TryAcceptFoodItem(AActor* ItemActor) const;

	// 서빙 완료 처리: 아이템 제거 + 점수 반영. 실제로는 지연 타이머 콜백으로 호출된다.
	UFUNCTION(BlueprintCallable, Category="Cooking|CustomerTable")
	void CompleteServing(AActor* ItemActor);
	
	bool IsEmpty() const;

	UFUNCTION(BlueprintPure, Category="Cooking|CustomerTable")
	AMetropiaCookingCustomerCharacter* GetCustomer() const { return CurrentCustomer; }

	// 클릭한 손님이 현재 테이블의 손님인지 확인한 뒤 첫 번째 음식을 서빙한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|CustomerTable")
	bool TryServeHeldFood(AActor* Interactor, AMetropiaCookingCustomerCharacter* ExpectedCustomer);
	
	UFUNCTION()
	void SetCustomer(AMetropiaCookingCustomerCharacter* NewCustomer);
	
	UFUNCTION()
	void ClearCustomer();
	
	UFUNCTION(BlueprintPure, Category="Cooking|CustomerTable")
	FTransform GetCustomerWaitTransform() const;

	// 음식이 놓일 자리. 앵커가 없으면 액터 트랜스폼으로 폴백한다.
	UFUNCTION(BlueprintPure, Category="Cooking|CustomerTable")
	FTransform GetFoodPlacementTransform() const;

	// 순수 계산부. AnchorTransform이 nullptr이면 앵커가 없는 경우다.
	// 스케일은 항상 1로 고정한다 — TryPutDown이 이 값을 SetActorTransform으로 그대로
	// 적용하므로, 테이블이나 앵커 기즈모의 스케일이 음식에 새는 것을 막아야 한다.
	static FTransform ComputeFoodPlacementTransform(
		const FTransform* AnchorTransform, const FTransform& ActorTransform);
	
	void OnCustomerReached();
	void OnCustomerLeave();	
	
	FVector GetWorldWaitSplinePointLocation(int32 index) const;
	int GetNextWaitSplinePointIndex() const;
	void IncreaseNextIndex();
	void DecreaseNextIndex();
	void ClearWaitIndex();
	bool IsWaitLineIsFull() const;
	
protected:
	virtual void BeginPlay() override;
	/*virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	virtual void SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused) override;*/
	virtual bool TryReceiveItem_Implementation(AActor* ItemActor) override;
	FName GetServedFoodId(const AActor* ItemActor);
	
	bool CanStartServing() const;
	void CreateCookingTimer(AActor* ItemActor);

	UPROPERTY(EditDefaultsOnly, Category="Cooking|CustomerTable", meta=(Categories="GameItems"))
	FGameplayTag FoodItemTag;

	// 음식을 받고 성공/실패 판정과 손님 반응이 시작되기까지의 시간. 음식이 놓이는 팝 연출을 보여 줄 만큼만 둔다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CustomerTable")
	float ServingDelaySeconds = 0.3f;

	// 음식이 테이블에 놓이는 순간의 반짝임. 비워두면 이펙트만 나오지 않는다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CustomerTable", meta=(Categories="Niagara"))
	FGameplayTag ServePopNiagaraTag;

	// 서빙 보상(+N)을 테이블 위 월드 공간에 띄운다.
	// bRemoveFromParentOnFinish가 false인 파생 WBP를 지정해야 두 번째부터도 뜬다.
	UPROPERTY(VisibleAnywhere, Category="Cooking|CustomerTable")
	TObjectPtr<UWidgetComponent> RewardPopupWidget;

	UPROPERTY(VisibleAnywhere, Category="Cooking|CustomerTable")
	TObjectPtr<USceneComponent> SceneRoot;
	
	UPROPERTY()
	TObjectPtr<AMetropiaCookingCustomerCharacter> CurrentCustomer;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CustomerTable")
	TObjectPtr<UStaticMeshComponent> RootMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CustomerTable")
	TObjectPtr<UBillboardComponent> CustomerWaitLocationComponent;

	// 음식이 놓일 상판 위 지점. CustomerWaitLocationComponent와 같은 앵커 패턴이다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CustomerTable")
	TObjectPtr<UBillboardComponent> FoodPlacementLocationComponent;	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CustomerTable")
	TObjectPtr<UStaticMeshComponent> FocusOverlayMeshComponent;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CustomerTable")
	TObjectPtr<UMaterialInterface> FocusOverlayMaterial;
	
	UPROPERTY()
	bool bIsCustomerReached = false;
	
private:
	// TableActors의 인덱스 + 1. 아직 스포너에 등록되지 않은 테이블은 0이다.
	UPROPERTY(Transient)
	int32 CustomerNumber = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Spawner", meta=(AllowPrivateAccess=true))
	TObjectPtr<USplineComponent> CustomerWaitSplineComponent; // 손님이 대기할 줄에 사용할 컴포넌트
	
	// 서빙 중인 음식을 추적하여 중복 수락과 취소 시 잔류를 방지한다.
	UPROPERTY()
	TObjectPtr<AActor> ServingItemActor;

	/** 현재 서빙을 시작한 플레이어다. 완료 전에 음식이 제거되어도 코인의 수집 대상을 보존한다. */
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> ServingInteractor;

	UPROPERTY()
	FTimerHandle ServingTimerHandle;	// 서빙 시간 딜레이 타이머
	
	int32 NextWaitSplinePointIndex = 0; // 손님이 올 다음 스플라인 위치 인덱스
};
