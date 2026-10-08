#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MeropiaCookingHeldItemComponent.generated.h"

class AMeropiaCookingItemActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeropiaOnHeldItemChangedNative, AActor*, NewHeldItem);

/**
 * @brief 요리 레벨 캐릭터가 손에 드는 아이템(최대 1개)을 관리하는 컴포넌트
 * @author 이성호
 * @details 플레이어가 아이템을 들 때 HandSocketName를 찾아서 해당 소켓에 아이템 메쉬를 부착합니다.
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
