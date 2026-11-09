/*
* [261105] 호버 외곽선 후처리 getter 추가(손님 스포너가 미리 카메라에 붙임, KAN-1131)
* @date 2026-11-05
*/

/*
* [261030] 반응 애님 재생 배율(Success/FailReactionPlayRate) 추가
* [261030] 테이블 점유 해제를 반응이 끝나는 시점(ReleaseTableSlot)으로 미룸
* @date 2026-10-30
*/

/*
* [261029] 이모트 위젯이 World 모드일 때 카메라를 향하도록 하는 빌보드 옵션(bBillboardEmote) 추가
* [261029] 대기 중 랜덤 Idle(WaitingIdleAnimations)과 서빙 결과 반응(Success/FailReactionAnimation) 슬롯 추가
*          반응 애님 길이만큼 퇴장 이동을 늦춘다. 슬롯이 비어 있으면 기존 동작과 같다
* @date 2026-10-29
*/

/*
* [261021] 손님 몸체 마우스 호버·클릭을 공통 주문 컨트롤러로 전달하고 호버 시 스텐실 기반 스크린 스페이스 외곽선 적용 추가
* @date 2026-10-21
*/

/*
* [261021] 테이블을 떠나기 전 서빙 성공 여부를 기록·조회하는 함수 추가
* @date 2026-10-21
*/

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
class UMaterialInterface;
class UOrderInteractionController;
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

	/** 공통 주문 컨트롤러가 호출한다. 주문 대기 중일 때만 아웃라인을 호버 머터리얼로 바꾼다. */
	void ApplyOrderHovered(bool bHovered);

protected:
	virtual void PostInitProperties() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void NotifyActorBeginCursorOver() override;
	virtual void NotifyActorEndCursorOver() override;
	virtual void NotifyActorOnClicked(FKey ButtonPressed) override;

public:
	virtual bool TryReceiveItem_Implementation(AActor* ItemActor) override;

	// 손님 스포너가 레벨 시작 때 이 후처리를 카메라에 미리 붙이려고 읽는다. ( 261105 : KAN-1131 )
	UMaterialInterface* GetHoverOutlinePostProcess() const { return HoverOutlinePostProcess; }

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
	
	// 식사 애니메이션 시작/종료. 테이블 액터는 더 이상 호출하지 않는다(서빙 딜레이 후 바로 성공/실패 반응).
	// BP 참조 호환을 위해 남겨 두었으며, 쓰려면 직접 호출해야 한다.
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
	
	// 서빙 완료 시 테이블이 LeaveTable 전에 기록한다. 인내심이 다해 떠나면 false로 남는다.
	void SetServeSucceeded(bool bSucceeded) { bServeSucceeded = bSucceeded; }
	bool IsServeSucceeded() const { return bServeSucceeded; }
	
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

	/** 호버 중인 손님의 CustomDepth 스텐실 경계에만 외곽선을 그리는 포스트프로세스 머터리얼이다. 비워 두면 호버 외곽선을 쓰지 않는다. */
	UPROPERTY(EditDefaultsOnly, Category="Character|Outline")
	TObjectPtr<UMaterialInterface> HoverOutlinePostProcess;

	/** 호버 중 손님 메시에 쓰는 스텐실 값이다. 포스트프로세스 머터리얼의 StencilId와 같아야 하며 다른 효과(실루엣 2, 눈 3)와 겹치지 않아야 한다. */
	UPROPERTY(EditDefaultsOnly, Category="Character|Outline", meta=(ClampMin="1", ClampMax="255"))
	int32 HoverOutlineStencilValue = 5;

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

	// 음식을 기다리는 동안(Waiting) 재생할 Idle 후보. 대기에 들어갈 때 비어 있지 않은 항목 중 하나를 한 번 골라 IdleAnimation 대신 쓴다.
	// 비어 있으면 IdleAnimation을 그대로 쓴다. 에셋은 BP 기본값에서 지정한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation|Waiting")
	TArray<TObjectPtr<UAnimSequenceBase>> WaitingIdleAnimations;

	// 주문과 맞는 음식을 받고 떠나기 전에 1회 재생한다. 비어 있으면 반응 없이 바로 떠난다. 에셋은 BP 기본값에서 지정한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation|Reaction")
	TObjectPtr<UAnimSequenceBase> SuccessReactionAnimation;

	// 틀린 음식을 받았거나 인내심이 다해 떠나기 전에 1회 재생한다. 비어 있으면 반응 없이 바로 떠난다. 에셋은 BP 기본값에서 지정한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation|Reaction")
	TObjectPtr<UAnimSequenceBase> FailReactionAnimation;

	// 반응 자세를 섞어 넣고 뺄 때 걸리는 시간(초). 0이면 즉시 전환한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation|Reaction", meta=(ClampMin="0.0", UIMin="0.0"))
	float ReactionBlendSeconds = 0.2f;

	// 성공 반응 애님의 재생 배율. 2면 두 배 빠르게 재생하고 퇴장 대기 시간도 그만큼 짧아진다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation|Reaction", meta=(ClampMin="0.1", UIMin="0.1"))
	float SuccessReactionPlayRate = 1.f;

	// 실패 반응 애님의 재생 배율. 성공 반응과 따로 조절한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Customer|Animation|Reaction", meta=(ClampMin="0.1", UIMin="0.1"))
	float FailReactionPlayRate = 1.f;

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

	// EmoteViewerWidget의 Widget Space가 World일 때, 표시되는 동안 카메라 평면에 정렬해 항상 정면으로 보이게 한다.
	// Screen 모드는 원래 화면을 향하므로 이 옵션과 무관하다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Customer|Emote")
	bool bBillboardEmote = true;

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
	// 자동화 테스트에서 대기 Idle 선택과 반응 재생 상태에 접근한다.
	friend class FMetropiaCookingCustomerWaitingIdleTest;
	friend class FMetropiaCookingCustomerReactionTest;

	// 대기에 들어갈 때 WaitingIdleAnimations에서 하나를 고른다. 후보가 없으면 비운다.
	void PickWaitingIdleAnimation();

	// 퇴장 이동을 시작한다. 서빙 결과에 맞는 반응 애님이 있으면 이동을 멈추고 그 길이만큼 기다린 뒤 떠난다.
	void StartDeparture();
	void FinishReactionAndDepart();

	// 배정된 테이블의 점유를 푼다. 반응이 끝나 떠나기 시작할 때 불러, 다음 손님이 반응 중인 손님과 겹쳐 오지 않게 한다.
	// 테이블의 현재 손님이 자신일 때만 푼다.
	void ReleaseTableSlot();

	void HandleOrderWidgetHidden();

	UOrderInteractionController* FindInteractionController() const;
	void RegisterBodyInteraction();
	void UnregisterBodyInteraction();
	void SetHoverOutline(bool bHovered);

	TWeakObjectPtr<UOrderInteractionController> InteractionController;
	bool bBodyHovered = false;
	bool bHoverOutlineActive = false;

	bool bIsEating = false;
	bool bServeSucceeded = false;
	bool bIsReacting = false;

	// 이번 대기에서 고른 Idle. 손님은 한 번만 대기하므로 퇴장 중에도 그대로 두어 자세가 튀지 않게 한다.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> CurrentWaitingIdle;

	FTimerHandle ReactionTimerHandle;

	UFUNCTION()
	void HideEmote();

	void UpdateEmoteBillboard();

	UPROPERTY()
	FTimerHandle EmoteHideTimerHandle;
};
