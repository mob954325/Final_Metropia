/*
* [261028] 아이템 GameplayTag와 공통 DataAsset으로 주문·소지 슬롯 배경색 통일
* @date 2026-10-28
*/

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "MeropiaCookingLevelCharacter.generated.h"

class UMetropiaAbilitySystemComponent;
class UMetropiaAbilitySetupComponent;
class UMetropiaRoutingRangeComponent;
class UMeropiaCookingHeldItemComponent;
class AMetropiaTrashCanActor;
class UMetropiaFootstepDustComponent;
class USkeletalMeshComponent;
class UWidgetComponent;
class UMetropiaCookingCoinAbsorberComponent;
class UMetropiaCookingHeldSlotsWidget;
class UMetropiaItemBackgroundColorDataAsset;
class AMetropiaCookingCustomerSpawner;

/**
 * @brief 요리 레벨에서 사용할 캐릭터 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMeropiaCookingLevelCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMeropiaCookingLevelCharacter();

	/** 코인의 흡수 도착 위치와 도착 이벤트를 제공한다. 보상 관리자는 주문의 첫 도착에만 판매가 전액을 지급한다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Components")
	TObjectPtr<UMetropiaCookingCoinAbsorberComponent> CoinAbsorberComponent;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category="Character|Outline")
	USkeletalMeshComponent* GetCharacterOutlineMeshComponent() const;

	UFUNCTION(BlueprintPure, Category="Cooking|Components")
	UMeropiaCookingHeldItemComponent* GetHeldItemComponent() const { return HeldItemComponent; }

	// 도마에서 썰기 중 등 외부 요인으로 플레이어 이동을 막는다. 잠그는 순간 남은 속도를 끊는다.
	// 입력 처리는 컨트롤러(Move/TickLaneMove)가 IsMovementLocked()를 보고 막는다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Movement")
	void SetMovementLocked(bool bLocked);

	UFUNCTION(BlueprintPure, Category="Cooking|Movement")
	bool IsMovementLocked() const { return bMovementLocked; }

	// [261028] 도마에서 칼질(연타 안내가 떠 있는) 동안 머리 위 재료 소지 패널을 숨긴다(KAN-1093). 도마가 부른다.
	void SetHeldPanelHiddenForChopping(bool bHide);

	// 강조와 실제 실행이 동일한 대상 선택 규칙을 사용한다.
	AActor* FindClosestWorldInteractable() const;

	UFUNCTION(BlueprintCallable, Category="Cooking|Trash")
	void SetTrashCanActor(AMetropiaTrashCanActor* NewTrashCan) { TrashCanActor = NewTrashCan; }

	// 지정된 TrashCanActor가 있으면 그것을, 없으면 월드에서 가장 가까운 쓰레기통을 반환한다.
	UFUNCTION(BlueprintPure, Category="Cooking|Trash")
	AMetropiaTrashCanActor* ResolveTrashCanActor() const;

	// 들고 있는 첫 아이템을 쓰레기통 DropPointBillboard 위치에 드랍하고 제거한다. 서버 전용.
	UFUNCTION(BlueprintCallable, Category="Cooking|Trash")
	bool TryDiscardHeldItemToTrashCan();

protected:
	virtual void PostInitProperties() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	// HeldItemComponent->OnHeldItemChangedNative에 물려서, 들고 있는 아이템이 바뀔 때마다
	// HeldItemIconWidget에 아이콘을 반영/숨김한다.
	UFUNCTION()
	void RefreshHeldItemIcon();

public:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:
	UPROPERTY(EditAnywhere, Category="Character|Outline")
	bool bEnableOccludedSilhouette = true;

	UPROPERTY(EditAnywhere, Category="Character|Outline", meta=(ClampMin="0", ClampMax="255", EditCondition="bEnableOccludedSilhouette"))
	int32 OccludedSilhouetteStencilValue = 2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USkeletalMeshComponent> CharacterOutline;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaAbilitySetupComponent> AbilitySetupComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaRoutingRangeComponent> RoutingRangeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMeropiaCookingHeldItemComponent> HeldItemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaFootstepDustComponent> FootstepDustComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UWidgetComponent> HeldItemIconWidget;

	// [261021] 머리 위 재료 소지 패널(3칸, 다음 칸 점선 회전). 지정하면 HeldItemIconWidget의 위젯을 이것으로 바꾼다(KAN-1021).
	// 비우면 예전 아이콘 위젯(WBP_CookingPlayerHeldWidget)을 그대로 쓴다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|HeldItem")
	TSubclassOf<UMetropiaCookingHeldSlotsWidget> HeldSlotsWidgetClass;

	// 주문 재료 엔트리와 동일한 에셋을 지정해 소지 슬롯에 전달한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|HeldItem")
	TObjectPtr<UMetropiaItemBackgroundColorDataAsset> ItemBackgroundColors;

	// 아이템 버리기(G키)의 목적지. 비어 있으면 가장 가까운 쓰레기통을 찾아 사용한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Trash")
	TObjectPtr<AMetropiaTrashCanActor> TrashCanActor;
	
private:
	// 상호작용 강조용
	void RefreshFocusedInteractable();
	void SetFocusedInteractable(AActor* NewTarget);

	// [261026] 머리 위 재료 패널은 장사 중에만 보인다(KAN-1048). 손님 스포너의 영업 시작/종료에 맞춰 다시 그린다.
	void BindCustomerSpawner();
	bool IsHeldItemIconAllowed();

	UFUNCTION()
	void HandleCustomerSpawnStart(float Duration);

	UFUNCTION()
	void HandleCustomerSpawnEnd();

	TWeakObjectPtr<AMetropiaCookingCustomerSpawner> CachedCustomerSpawner;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> FocusedInteractable;

	FTimerHandle InteractionFocusTimerHandle;

	bool bMovementLocked = false;
	bool bHeldPanelHiddenForChopping = false;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Interaction")
	float InteractionFocusUpdateInterval = 0.05f;
};
