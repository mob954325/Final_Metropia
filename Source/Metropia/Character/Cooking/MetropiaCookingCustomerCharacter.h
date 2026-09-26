/*
* [260923] 손님 테이블 도착 시 주문 정보를 전달하는 델리게이트 추가
* [260923] 주문·퇴장 델리게이트에 손님 식별 인자 추가
* [260923] 인내심 타이머의 남은 비율 조회 함수 추가
* @date 2026-09-23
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

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

public:
	virtual bool TryReceiveItem_Implementation(AActor* ItemActor) override;
	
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
	UFUNCTION()
	void OnPatienceExpired();

	void SetOrderWidgetImage() const;
	AMetropiaItemActor* GetDefaultItemActor() const;

	// 지금 상태에 맞는 애님으로 교체한다. 대상이 바뀔 때만 PlayAnimation을 호출한다 —
	// 매 프레임 같은 애님을 다시 넣으면 0프레임부터 재생돼 제자리걸음이 된다.
	void RefreshAnimation();

	// 손님은 Idle / Move / Eating 셋뿐이고 모두 루프 애님이라, ABP나 몽타주 없이
	// 스켈레탈 메시 단일 노드 모드로 직접 재생한다. MyAlice_ 세트를 BP에서 지정한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation")
	TObjectPtr<UAnimSequenceBase> MoveAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation")
	TObjectPtr<UAnimSequenceBase> EatingAnimation;

	// Idle/Move를 가르는 속도 임계값(cm/s).
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation", meta=(ClampMin="0.0", UIMin="0.0"))
	float MoveAnimationSpeedThreshold = 3.f;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UWidgetComponent> OrderViewerWidget;

	// OrderViewerWidget과 같은 UWorldIconWidget을 내용물로 쓴다. 머리 위 오프셋만 다르다.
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
	// 지금 재생 중인 애님. 중복 재생을 막는 비교용으로만 쓴다.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> CurrentAnimation;

	bool bIsEating = false;

	UFUNCTION()
	void HideEmote();

	UPROPERTY()
	FTimerHandle EmoteHideTimerHandle;
};
