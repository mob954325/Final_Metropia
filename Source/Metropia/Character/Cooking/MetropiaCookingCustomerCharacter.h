/*
* [261014] 모자(Crowd_Cap) 착용 확률 변수(HatSpawnChance) 추가
* @date 2026-10-14
* [261001] 주문 위젯 Exit 완료 후 컴포넌트 숨김 콜백 추가
* @date 2026-10-01
* [260923] 손님 테이블 도착 시 주문 정보를 전달하는 델리게이트 추가
* [260923] 주문·퇴장 델리게이트에 손님 식별 인자 추가
* [260923] 인내심 타이머의 남은 비율 조회 함수 추가
* @date 2026-09-23
* [261001] 주문 위젯 갱신 함수 이름 변경(SetOrderWidgetImage -> RefreshOrderWidget)
* @date 2026-10-01
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Metropia/Actor/Cooking/MetropiaCookingOrderType.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
#include "MetropiaCookingCustomerCharacter.generated.h"

class UAnimSequenceBase;
class UWidgetComponent;
class UMetropiaFootstepDustComponent;
class USkeletalMeshComponent;
class UTexture2D;
class AMeropiaCookingCustomerTableActor;
class AMetropiaCookingCustomerCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCustomerDespawn, class AMetropiaCookingCustomerCharacter*, Customer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCustomerReachedTableSignature, AMetropiaCookingCustomerCharacter*, Customer, FMetropiaCookingOrderDef, Order);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCustomerLeavedTableSignature, AMetropiaCookingCustomerCharacter*, Customer, FMetropiaCookingOrderDef, Order);

/**
 * @brief 손님 캐릭터 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaCookingCustomerCharacter : public ACharacter, public IMeropiaCookingItemReceiverInterface
{
	GENERATED_BODY()

public:
	AMetropiaCookingCustomerCharacter();

	UFUNCTION(BlueprintPure, Category="Character|Outline")
	USkeletalMeshComponent* GetCharacterOutlineMeshComponent() const;

protected:
	virtual void PostInitProperties() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

public:
	virtual bool TryReceiveItem_Implementation(AActor* ItemActor) override;

	UFUNCTION(BlueprintCallable, Category="Cooking|Customer")
	bool TryServeHeldFood(AActor* Interactor);

	/** 성공한 서빙에서 생성할 최소 코인 개수다. 연출 개수이며 총 보상은 음식 판매가를 유지한다. 0~200개로 제한된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Customer|CoinReward", meta=(ClampMin="0", ClampMax="200"))
	int32 MinCoinCount = 8;

	/** 성공한 서빙에서 생성할 최대 코인 개수다. 최소와 최대 사이에서 균등하게 선택하며 둘 다 0이면 연출 없이 즉시 지급한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Customer|CoinReward", meta=(ClampMin="0", ClampMax="200"))
	int32 MaxCoinCount = 12;

	/** 손님 로컬 좌표 기준 코인 분출 중심의 위치다. 단위는 cm이며 손님이 퇴장해도 생성된 코인은 그 위치에서 독립적으로 움직인다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Customer|CoinReward")
	FVector CoinSpawnOffset = FVector(0.f, 0.f, 30.f);

	/** 최소·최대가 뒤집히거나 범위를 벗어나도 유효한 개수를 반환한다. */
	UFUNCTION(BlueprintPure, Category="Cooking|Customer|CoinReward")
	int32 GetRandomRewardCoinCount() const;
	
	// 식사 애니메이션 시작/종료. 서빙 타이머를 만드는 테이블 액터에서 호출한다
	// (AMeropiaCookingCustomerTableActor::CreateCookingTimer / CompleteServing).
	UFUNCTION(BlueprintCallable, Category="Cooking|Customer|Animation")
	void StartEatingAnimation();

	UFUNCTION(BlueprintCallable, Category="Cooking|Customer|Animation")
	void StopEatingAnimation();

	// 머리 위에 감정 아이콘을 띄우고 EmoteVisibleSeconds 후 자동으로 숨긴다.
	// 아이콘이 등록되지 않은 감정이면 아무것도 하지 않는다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Customer|Emote")
	void ShowEmote(EMetropiaCookingEmote Emote);

	void StartPatienceTimer();
	UFUNCTION(BlueprintPure, Category="Cooking|Customer")
	float GetRemainingPatienceRatio() const;
	
	FMetropiaCookingOrderDef GetOrder() const;
	void SetOrder(const FMetropiaCookingOrderDef& NewOrder);	
	bool CheckOrder(FName ItemID) const;
	
	EMetropiaCookingCustomerState GetState() const;
	void SetState(EMetropiaCookingCustomerState NewState);
	
	int GetTargetWaitSplineIndex() const;
	void SetTargetWaitSplineIndex(int targetIndex);
	
	UFUNCTION(BlueprintPure, Category="Cooking|Customer")
	AMeropiaCookingCustomerTableActor* GetAssignedTable() const;
	
	UFUNCTION(BlueprintCallable, Category="Cooking|Customer")
	void SetAssignedTable(AMeropiaCookingCustomerTableActor* NewTable);
	
	UFUNCTION(BlueprintCallable, Category="Cooking|Customer")
	void LeaveTable();
	
	void SetReturnPosition(const FVector& TargetVector);
	FVector GetReturnPosition() const;
	
	void OnReachedTable();
	void OnReachedReturnPoint();	
	
	// EndPlay시 호출하는 델리게이트
	FOnCustomerDespawn OnCustomerDespawnDelegate;

	// 손님 주문할때 호출하는 델리게이트
	UPROPERTY(BlueprintAssignable, Category="Cooking|Customer")
	FOnCustomerReachedTableSignature OnCustomerReachedTableSignature;
	
	// 손님 나갈때 호출하는 델리게이트
	UPROPERTY(BlueprintAssignable, Category="Cooking|Customer")
	FOnCustomerLeavedTableSignature OnCustomerLeavedTableSignature;
	
protected:
	UPROPERTY(EditAnywhere, Category="Character|Outline")
	bool bEnableOccludedSilhouette = true;

	UPROPERTY(EditAnywhere, Category="Character|Outline", meta=(ClampMin="0", ClampMax="255", EditCondition="bEnableOccludedSilhouette"))
	int32 OccludedSilhouetteStencilValue = 2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USkeletalMeshComponent> CharacterOutline;

	UFUNCTION()
	void OnPatienceExpired();

	// 주문 위젯(UCustomerOrderWidget)이 현재 Order로 음식·재료 표시를 다시 채우게 한다.
	void RefreshOrderWidget() const;
	AMetropiaItemActor* GetDefaultItemActor() const;

	// 속도와 식사 상태를 전용 애님 인스턴스에 전달해 자세를 부드럽게 블렌딩한다.
	void RefreshAnimation();

	// 전용 애님 인스턴스에서 대기·걷기·식사를 블렌딩한다. 기존 BP 애님 설정을 사용한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation")
	TObjectPtr<UAnimSequenceBase> MoveAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation")
	TObjectPtr<UAnimSequenceBase> EatingAnimation;

	// Idle/Move를 가르는 속도 임계값(cm/s).
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation", meta=(ClampMin="0.0", UIMin="0.0"))
	float MoveAnimationSpeedThreshold = 3.f;

	// 이동 시작과 정지 시 대기·걷기 자세를 섞는 시간(초). 0이면 즉시 전환한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation", meta=(ClampMin="0.0", UIMin="0.0"))
	float MoveAnimationBlendInSeconds = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation", meta=(ClampMin="0.0", UIMin="0.0"))
	float MoveAnimationBlendOutSeconds = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation", meta=(ClampMin="0.0", UIMin="0.0"))
	float EatingAnimationBlendSeconds = 0.15f;
	
	// BP에 등록된 모자(Crowd_Cap)를 쓰고 나올 확률. 0이면 항상 맨머리, 1이면 항상 착용한다.
	// 모자를 달지 않은 BP는 영향받지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Customer|Hat", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float HatSpawnChance = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UWidgetComponent> OrderViewerWidget;

	// OrderViewerWidget과 같은 UWorldIconWidget을 내용물로 쓴다. 머리 위 오프셋만 다르다.
	// (261001 이후 OrderViewerWidget은 UCustomerOrderWidget을 쓰므로, 이 위젯만 UWorldIconWidget 기반 WBP를 쓴다.)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="UI")
	TObjectPtr<UWidgetComponent> EmoteViewerWidget;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Emote")
	TMap<EMetropiaCookingEmote, TObjectPtr<UTexture2D>> EmoteIcons;

	// 0을 허용하면 SetTimer가 조용히 타이머를 걸지 않아 아이콘이 영원히 남는다(PlacePopStartScale과
	// 동일한 이유로 ClampMin을 0보다 크게 잡는다).
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Emote", meta=(ClampMin="0.01"))
	float EmoteVisibleSeconds = 1.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaFootstepDustComponent> FootstepDustComponent;

	UPROPERTY()	
	FTimerHandle PatienceTimerHandle;	
	
	UPROPERTY()	
	FMetropiaCookingOrderDef Order;
	
	UPROPERTY()	
	EMetropiaCookingCustomerState State = EMetropiaCookingCustomerState::MovingToTable;
	
	// 컨트롤러가 해제된 EndPlay에서도 대기 위치를 확인할 수 있도록 캐릭터가 보관한다.
	int TargetSplineIndex = -1;
		
	UPROPERTY()	
	TWeakObjectPtr<AMeropiaCookingCustomerTableActor> AssignedTable; // 배정된 테이블 
	
	UPROPERTY()
	FVector ReturnLocation = FVector(0.0f, 0.0f, 0.0f);

private:
	void HandleOrderWidgetHidden();

	bool bIsEating = false;

	UFUNCTION()
	void HideEmote();

	UPROPERTY()
	FTimerHandle EmoteHideTimerHandle;
};
