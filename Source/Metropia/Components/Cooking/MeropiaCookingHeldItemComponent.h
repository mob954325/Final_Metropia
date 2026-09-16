#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MeropiaCookingHeldItemComponent.generated.h"

class AMeropiaCookingItemActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMeropiaOnHeldItemChangedNative);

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
	bool TryPickUp(AActor* WorldItemActor); // 아이템 획득하기

	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	AActor* TryPutDown(const FTransform& TargetTransform); // 특정 위치에 아이템 엑터 생성하기

	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryThrow(const FVector& AvatarLocation, const FVector& Direction, float Speed); // 아이템 던지기

	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	bool IsHolding() const; // 아이템을 들고 있는지 확인
	
	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	bool IsFull() const; // 들고 있는 아이템들의 개수가 최대인지 확인
	
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	void ClearHeldItems();	// 현재 들고 있는 아이템 모두 제거
	
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryAcquireItem(TSubclassOf<AMeropiaCookingItemActor> ItemActorClass); // 아이템 바로 등록하기
	
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryDiscardItem(AMeropiaCookingItemActor* ItemActor); // 아이템 제거하기

	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	AMeropiaCookingItemActor* GetHeldItem(int32 index = 0) const; // 인덱스의 아이템에 접근
	
	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	TArray<AMeropiaCookingItemActor*> GetHeldAllItem() const { return HeldItemActors; }

	UPROPERTY(EditDefaultsOnly, Category="Cooking|HeldItem")
	FName HandSocketName = TEXT("ItemHandSocket"); // 아이템 들 때 아이템을 생성할 소켓 위치

protected:
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|HeldItem")
	void OnHeldItemChanged();
	
	void NotifyHeldItemsChanged();

private:
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	AMeropiaCookingItemActor* GetFirstHeldItem();
	
	UFUNCTION()
	void OnRep_HeldItemActor();

	void AttachToHand(AMeropiaCookingItemActor* ItemActor) const;
	void DetachFromHand(AMeropiaCookingItemActor* ItemActor) const;
	
	UPROPERTY(ReplicatedUsing=OnRep_HeldItemActor)
	TArray<TObjectPtr<AMeropiaCookingItemActor>> HeldItemActors;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|HeldItem", meta=(AllowPrivateAccess=true))
	int32 MaxHeldCount = 3;
};
