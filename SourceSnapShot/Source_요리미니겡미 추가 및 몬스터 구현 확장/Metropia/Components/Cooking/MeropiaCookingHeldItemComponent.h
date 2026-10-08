#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MeropiaCookingHeldItemComponent.generated.h"

class AMeropiaCookingItemActor;

// OnHeldItemChanged(BlueprintImplementableEvent, BP 전용)와 별개로 네이티브 C++ 코드가
// 구독할 수 있도록 만든 델리게이트. 예: 캐릭터가 들고 있는 아이템 아이콘을 갱신할 때 사용.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeropiaOnHeldItemChangedNative, AActor*, NewHeldItem);

/**
 * @brief 요리 레벨 캐릭터가 손에 드는 아이템(최대 1개)을 관리하는 컴포넌트
 */
UCLASS(ClassGroup=(Cooking), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMeropiaCookingHeldItemComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMeropiaCookingHeldItemComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 네이티브 C++ 코드에서 구독할 수 있는 델리게이트. OnRep_HeldItemActor가
	// OnHeldItemChanged(BP 이벤트)와 함께 이 델리게이트도 브로드캐스트한다.
	UPROPERTY(BlueprintAssignable, Category="Cooking|HeldItem")
	FMeropiaOnHeldItemChangedNative OnHeldItemChangedNative;

	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryPickUp(AActor* WorldItemActor);

	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	AActor* TryPutDown(const FTransform& TargetTransform);

	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryThrow(const FVector& Direction, float Speed);

	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	bool IsHolding() const;

	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	AMeropiaCookingItemActor* GetHeldItem() const { return HeldItemActor; }

	UPROPERTY(EditDefaultsOnly, Category="Cooking|HeldItem")
	FName HandSocketName = TEXT("ItemHandSocket");

protected:
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|HeldItem")
	void OnHeldItemChanged(AActor* NewHeldItem);

private:
	UPROPERTY(ReplicatedUsing=OnRep_HeldItemActor)
	TObjectPtr<AMeropiaCookingItemActor> HeldItemActor;

	UFUNCTION()
	void OnRep_HeldItemActor();

	void AttachToHand(AMeropiaCookingItemActor* ItemActor) const;
	void DetachFromHand(AMeropiaCookingItemActor* ItemActor) const;
};
