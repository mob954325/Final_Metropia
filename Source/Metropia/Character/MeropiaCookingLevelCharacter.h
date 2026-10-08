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

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category="Character|Outline")
	USkeletalMeshComponent* GetCharacterOutlineMeshComponent() const;

	UFUNCTION(BlueprintPure, Category="Cooking|Components")
	UMeropiaCookingHeldItemComponent* GetHeldItemComponent() const { return HeldItemComponent; }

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

	// 아이템 버리기(G키)의 목적지. 비어 있으면 가장 가까운 쓰레기통을 찾아 사용한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Trash")
	TObjectPtr<AMetropiaTrashCanActor> TrashCanActor;
	
private:
	// 상호작용 강조용
	void RefreshFocusedInteractable();
	void SetFocusedInteractable(AActor* NewTarget);

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> FocusedInteractable;

	FTimerHandle InteractionFocusTimerHandle;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Interaction")
	float InteractionFocusUpdateInterval = 0.05f;
};
