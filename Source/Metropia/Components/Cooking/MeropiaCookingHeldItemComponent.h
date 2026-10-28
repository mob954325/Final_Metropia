#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MeropiaCookingHeldItemComponent.generated.h"

class AMeropiaCookingItemActor;
class AMetropiaTrashCanActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMeropiaOnHeldItemChangedNative);

/**
 * @brief 요리 레벨 캐릭터가 손에 드는 아이템(최대 MaxHeldCount개, 같은 종류 재료는 중복 불가, 완성 음식과 재료는 동시에 불가)을 관리하는 컴포넌트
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

	// 같은 종류의 재료(GameItems.Ingredients.*)를 이미 들고 있는지 확인. 재료마다 하나씩만 집게 하기 위해 쓴다.
	// 재료가 아니거나 종류 태그가 없는 아이템은 항상 false(완성 음식 등은 제한하지 않는다).
	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	bool IsHoldingSameIngredient(const FGameplayTag& ItemType) const;

	// 완성 음식(GameItems.Foods)과 재료(GameItems.Ingredients)는 한 손에 함께 들 수 없다.
	// 이미 들고 있는 아이템과 함께 들 수 있는지 확인한다. 음식/재료가 아닌 종류와 태그가 없는 아이템은 제한하지 않는다.
	// [261021] 김을 뺀 재료는 MaxIngredientCountExceptNori개까지만 함께 들 수 있다(재료통 비활성화도 이 판정을 따른다).
	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	bool CanHoldTogetherWithItemType(const FGameplayTag& ItemType) const;

	// 월드 아이템 액터 기준 버전. 도마가 완성품을 넘기기 전에 받을 수 있는지 확인할 때 쓴다.
	bool CanHoldTogetherWithItem(const AActor* WorldItemActor) const;

	// 아이템 클래스 기준 버전. 스폰하기 전(재료 상자 등)에 막힐지 확인할 때 쓴다.
	bool CanHoldTogetherWithItemClass(const TSubclassOf<AMeropiaCookingItemActor>& ItemActorClass) const;

	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	void ClearHeldItems();	// 현재 들고 있는 아이템 모두 제거
	
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryAcquireItem(TSubclassOf<AMeropiaCookingItemActor> ItemActorClass); // 아이템 바로 등록하기
	
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryDiscardItem(AMeropiaCookingItemActor* ItemActor); // 아이템 제거하기

	// 가장 마지막 보유 아이템을 쓰레기통의 DropPointBillboard 위치에 드랍하고 제거한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryDropToTrashCan(AMetropiaTrashCanActor* TrashCan);

	// 선택한 보유 아이템을 파괴하지 않고 이관하며 나머지 아이템의 순서를 유지한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	bool TryReleaseItem(AMeropiaCookingItemActor* ItemActor);

	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	AMeropiaCookingItemActor* GetHeldItem(int32 index = 0) const; // 인덱스의 아이템에 접근
	
	UFUNCTION(BlueprintPure, Category="Cooking|HeldItem")
	TArray<AMeropiaCookingItemActor*> GetHeldAllItem() const;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|HeldItem")
	FName HandSocketName = TEXT("ItemHandSocket"); // 아이템 들 때 아이템을 생성할 소켓 위치

protected:
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|HeldItem")
	void OnHeldItemChanged();
	
	void NotifyHeldItemsChanged();

private:
	UFUNCTION(BlueprintCallable, Category="Cooking|HeldItem")
	AMeropiaCookingItemActor* GetFirstHeldItem();

	AMeropiaCookingItemActor* GetLastHeldItem() const; // 유효한 마지막 보유 아이템

	UFUNCTION()
	void OnRep_HeldItemActor();

	UFUNCTION()
	void OnHeldActorDestroyed(AActor* DestroyedActor);

	void RemoveHeldActor(AMeropiaCookingItemActor* ItemActor);

	void AttachToHand(AMeropiaCookingItemActor* ItemActor) const;
	void DetachFromHand(AMeropiaCookingItemActor* ItemActor) const;
	
	UPROPERTY(ReplicatedUsing=OnRep_HeldItemActor)
	TArray<TObjectPtr<AMeropiaCookingItemActor>> HeldItemActors;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|HeldItem", meta=(AllowPrivateAccess=true))
	int32 MaxHeldCount = 3;

	// [261021] 머리 위 패널은 칸 1이 김 전용, 칸 2·3이 재료 칸이다(KAN-1021).
	// 김(이 태그)을 뺀 재료는 이 개수까지만 집을 수 있다. 0 이하면 제한하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|HeldItem", meta=(AllowPrivateAccess=true))
	int32 MaxIngredientCountExceptNori = 2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|HeldItem", meta=(AllowPrivateAccess=true))
	FName NoriItemTypeName = TEXT("GameItems.Ingredients.Kimbap");
};
