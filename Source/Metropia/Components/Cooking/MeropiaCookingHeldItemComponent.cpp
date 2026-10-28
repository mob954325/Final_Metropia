#include "MeropiaCookingHeldItemComponent.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Components/SkeletalMeshComponent.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Cooking/MetropiaTrashCanActor.h"
#include "Items/Components/Inv_ItemComponent.h"

namespace
{
	FGameplayTag GetCookingItemType(const AMetropiaItemActor* Item)
	{
		const UInv_ItemComponent* ItemComponent = IsValid(Item) ? Item->GetItemComponent() : nullptr;
		return IsValid(ItemComponent) ? ItemComponent->GetItemManifest().GetItemType() : FGameplayTag();
	}
}

UMeropiaCookingHeldItemComponent::UMeropiaCookingHeldItemComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMeropiaCookingHeldItemComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMeropiaCookingHeldItemComponent, HeldItemActors);
}

bool UMeropiaCookingHeldItemComponent::TryPickUp(AActor* WorldItemActor)
{
	const AActor* OwnerActor = GetOwner();
	if (IsValid(OwnerActor) && !OwnerActor->HasAuthority())
	{
		return false;
	}

	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(WorldItemActor);
	if (IsFull() || !IsValid(CookingItemActor) || CookingItemActor->GetHoldingComponent()
		|| HeldItemActors.Contains(CookingItemActor))
	{
		return false;
	}

	// 같은 종류의 재료는 하나만 집을 수 있다.
	if (IsHoldingSameIngredient(GetCookingItemType(CookingItemActor)))
	{
		return false;
	}

	// 완성 음식과 재료는 함께 들 수 없다.
	if (!CanHoldTogetherWithItemType(GetCookingItemType(CookingItemActor)))
	{
		return false;
	}

	CookingItemActor->SetHoldingComponent(this);
	CookingItemActor->SetPhysicsEnabled(false, false);
	HeldItemActors.Add(CookingItemActor);
	// AttachToHand(CookingItemActor); // note 이거 제거하면 던지는 것도 안됨. 손에 안들게 하고, 던질 때 아이템 생성해서 던지는 것으로 변경해야함.
	NotifyHeldItemsChanged();
	
	return true;
}

AActor* UMeropiaCookingHeldItemComponent::TryPutDown(const FTransform& TargetTransform)
{
	const AActor* OwnerActor = GetOwner();
	if (IsValid(OwnerActor) && !OwnerActor->HasAuthority())
	{
		return nullptr;
	}

	if (!IsHolding())
	{
		return nullptr;
	}

	AMeropiaCookingItemActor* PutDownActor = GetFirstHeldItem();
	if (!PutDownActor) return nullptr;
	RemoveHeldActor(PutDownActor); // 배열에서 제거	
	
	DetachFromHand(PutDownActor);
	PutDownActor->SetActorLocationAndRotation(TargetTransform.GetLocation(), TargetTransform.GetRotation());
	PutDownActor->SetActorScale3D(PutDownActor->GetOriginalItemScale());

	NotifyHeldItemsChanged();
	return PutDownActor;
}

bool UMeropiaCookingHeldItemComponent::TryThrow(const FVector& AvatarLocation, const FVector& Direction, float Speed)
{
	const AActor* OwnerActor = GetOwner();
	if (IsValid(OwnerActor) && !OwnerActor->HasAuthority())
	{
		return false;
	}

	if (!IsHolding() || Direction.IsNearlyZero() || Speed <= 0.f)
	{
		return false;
	}

	AMeropiaCookingItemActor* PutDownActor = GetFirstHeldItem();
	if (!PutDownActor) return false;	
	
	RemoveHeldActor(PutDownActor);
	DetachFromHand(PutDownActor);

	// 들고 있는 동안 아이템은 손에 부착되지 않고 집은 자리(또는 스폰 자리)에 숨겨진 채 남아 있다.
	// 물리를 켜기 직전에 플레이어 앞으로 순간이동시키되, TeleportPhysics로 물리 바디 위치까지 즉시
	// 동기화한다. 그렇지 않으면 바디가 이전 위치에 남아 그 자리에서 던져진다.
	const FVector SpawnLocation = AvatarLocation + Direction.GetSafeNormal() * 5.f;
	PutDownActor->SetActorLocation(SpawnLocation, false, nullptr, ETeleportType::TeleportPhysics);
	PutDownActor->SetActorScale3D(PutDownActor->GetOriginalItemScale());
	if (!PutDownActor->Launch(Direction, Speed))
	{
		PutDownActor->SetHoldingComponent(this);
		HeldItemActors.Insert(PutDownActor, 0);
		NotifyHeldItemsChanged();
		return false;
	}

	NotifyHeldItemsChanged();
	return true;
}

/**
 * @brief 현재 플레이어가 아이템을 최대로 들고 있는 지 확인하는 함수
 * @author 이성호
 * @return 현재 플레이어가 아이템을 다 들고 있는지 여부
 */
bool UMeropiaCookingHeldItemComponent::IsHolding() const
{
	return !GetHeldAllItem().IsEmpty();
}

bool UMeropiaCookingHeldItemComponent::IsFull() const
{
	return GetHeldAllItem().Num() >= MaxHeldCount;
}

bool UMeropiaCookingHeldItemComponent::IsHoldingSameIngredient(const FGameplayTag& ItemType) const
{
	const FGameplayTag IngredientRootTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ingredients"), false);
	if (!ItemType.IsValid() || !IngredientRootTag.IsValid() || !ItemType.MatchesTag(IngredientRootTag))
	{
		return false;
	}

	for (const AMeropiaCookingItemActor* HeldItem : GetHeldAllItem())
	{
		if (GetCookingItemType(HeldItem).MatchesTagExact(ItemType))
		{
			return true;
		}
	}
	return false;
}

bool UMeropiaCookingHeldItemComponent::CanHoldTogetherWithItemType(const FGameplayTag& ItemType) const
{
	const FGameplayTag FoodRootTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Foods"), false);
	const FGameplayTag IngredientRootTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ingredients"), false);
	if (!ItemType.IsValid() || !FoodRootTag.IsValid() || !IngredientRootTag.IsValid())
	{
		return true;
	}

	const bool bIncomingFood = ItemType.MatchesTag(FoodRootTag);
	const bool bIncomingIngredient = ItemType.MatchesTag(IngredientRootTag);
	if (!bIncomingFood && !bIncomingIngredient)
	{
		return true;
	}

	for (const AMeropiaCookingItemActor* HeldItem : GetHeldAllItem())
	{
		const FGameplayTag HeldType = GetCookingItemType(HeldItem);
		if ((bIncomingFood && HeldType.MatchesTag(IngredientRootTag))
			|| (bIncomingIngredient && HeldType.MatchesTag(FoodRootTag)))
		{
			return false;
		}
	}

	// [261021] 칸 2·3(재료 칸)이 모두 차 있으면 김이 아닌 재료는 더 집을 수 없다(KAN-1021).
	const FGameplayTag NoriTag = FGameplayTag::RequestGameplayTag(NoriItemTypeName, false);
	if (bIncomingIngredient && MaxIngredientCountExceptNori > 0 && !(NoriTag.IsValid() && ItemType.MatchesTagExact(NoriTag)))
	{
		int32 HeldIngredientCount = 0;
		for (const AMeropiaCookingItemActor* HeldItem : GetHeldAllItem())
		{
			const FGameplayTag HeldType = GetCookingItemType(HeldItem);
			if (HeldType.MatchesTag(IngredientRootTag) && !(NoriTag.IsValid() && HeldType.MatchesTagExact(NoriTag)))
			{
				++HeldIngredientCount;
			}
		}
		if (HeldIngredientCount >= MaxIngredientCountExceptNori)
		{
			return false;
		}
	}
	return true;
}

bool UMeropiaCookingHeldItemComponent::CanHoldTogetherWithItem(const AActor* WorldItemActor) const
{
	return CanHoldTogetherWithItemType(GetCookingItemType(Cast<AMetropiaItemActor>(WorldItemActor)));
}

bool UMeropiaCookingHeldItemComponent::CanHoldTogetherWithItemClass(
	const TSubclassOf<AMeropiaCookingItemActor>& ItemActorClass) const
{
	return !ItemActorClass
		|| CanHoldTogetherWithItemType(GetCookingItemType(ItemActorClass->GetDefaultObject<AMeropiaCookingItemActor>()));
}

void UMeropiaCookingHeldItemComponent::ClearHeldItems()
{
	if (!IsValid(GetOwner()) || !GetOwner()->HasAuthority()) return;
	// 소모한 보유 액터가 숨겨진 채 월드에 남지 않도록 정리한다.
	const TArray<AMeropiaCookingItemActor*> Items = GetHeldAllItem();
	for (AMeropiaCookingItemActor* Item : Items)
	{
		RemoveHeldActor(Item);
		Item->Destroy();
	}
	HeldItemActors.Empty();
	NotifyHeldItemsChanged();
}

/**
 * @brief 아이템을 바로 획득하는 함수 (바로 손에 듬)
 * @author 이성호
 * @param ItemActorClass 아이템 대상
 * @return 실행 여부
 */
bool UMeropiaCookingHeldItemComponent::TryAcquireItem(TSubclassOf<AMeropiaCookingItemActor> ItemActorClass)
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor) || !OwnerActor->HasAuthority() || !ItemActorClass || IsFull())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return false;
	}

	// 스폰 전에 같은 종류의 재료인지 확인한다. 스폰 후 TryPickUp이 거절하면 액터가 한 번 생겼다 사라진다.
	if (IsHoldingSameIngredient(GetCookingItemType(ItemActorClass->GetDefaultObject<AMeropiaCookingItemActor>()))
		|| !CanHoldTogetherWithItemClass(ItemActorClass))
	{
		return false;
	}

	// 지연 스폰 시작
	const FTransform SpawnTransform = OwnerActor->GetActorTransform();
	AMeropiaCookingItemActor* SpawnedItem = World->SpawnActorDeferred<AMeropiaCookingItemActor>(
		ItemActorClass, SpawnTransform, OwnerActor, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (!IsValid(SpawnedItem))
	{
		return false;
	}

	SpawnedItem->PrepareForInventory();
	SpawnedItem->FinishSpawning(SpawnTransform);
	if (!IsValid(SpawnedItem)) return false;

	if (!TryPickUp(SpawnedItem))
	{
		SpawnedItem->Destroy();
		return false;
	}

	return true;
}

bool UMeropiaCookingHeldItemComponent::TryDiscardItem(AMeropiaCookingItemActor* ItemActor)
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor) || !OwnerActor->HasAuthority() || !IsValid(ItemActor)
		|| !HeldItemActors.Contains(ItemActor))
	{
		return false;
	}
	
	RemoveHeldActor(ItemActor);
	ItemActor->Destroy();	
	NotifyHeldItemsChanged();	
	
	return true;
}

bool UMeropiaCookingHeldItemComponent::TryDropToTrashCan(AMetropiaTrashCanActor* TrashCan)
{
	const AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor) || !OwnerActor->HasAuthority() || !IsValid(TrashCan))
	{
		return false;
	}

	AMeropiaCookingItemActor* ItemActor = GetLastHeldItem();
	if (!IsValid(ItemActor))
	{
		return false;
	}

	const int32 OriginalIndex = HeldItemActors.IndexOfByKey(ItemActor);
	RemoveHeldActor(ItemActor);
	DetachFromHand(ItemActor);

	if (!TrashCan->DropAndDiscardItem(ItemActor))
	{
		// 쓰레기통이 거절하면 원래 순서 그대로 손에 든 상태로 되돌린다.
		ItemActor->SetHoldingComponent(this);
		HeldItemActors.Insert(ItemActor, FMath::Clamp(OriginalIndex, 0, HeldItemActors.Num()));
		NotifyHeldItemsChanged();
		return false;
	}

	NotifyHeldItemsChanged();
	return true;
}

bool UMeropiaCookingHeldItemComponent::TryReleaseItem(AMeropiaCookingItemActor* ItemActor)
{
	const AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor) || !OwnerActor->HasAuthority() || !IsValid(ItemActor)
		|| !HeldItemActors.Contains(ItemActor))
	{
		return false;
	}

	RemoveHeldActor(ItemActor);
	DetachFromHand(ItemActor);
	NotifyHeldItemsChanged();
	return true;
}

AMeropiaCookingItemActor* UMeropiaCookingHeldItemComponent::GetHeldItem(int32 index) const
{
	const TArray<AMeropiaCookingItemActor*> Items = GetHeldAllItem();
	return Items.IsValidIndex(index) ? Items[index] : nullptr;
}

TArray<AMeropiaCookingItemActor*> UMeropiaCookingHeldItemComponent::GetHeldAllItem() const
{
	TArray<AMeropiaCookingItemActor*> Items;
	for (AMeropiaCookingItemActor* Item : HeldItemActors)
	{
		if (IsValid(Item)) Items.Add(Item);
	}
	return Items;
}

void UMeropiaCookingHeldItemComponent::RemoveHeldActor(AMeropiaCookingItemActor* ItemActor)
{
	HeldItemActors.Remove(ItemActor);
	ItemActor->OnDestroyed.RemoveDynamic(this, &ThisClass::OnHeldActorDestroyed);
	ItemActor->SetHoldingComponent(nullptr);
}

void UMeropiaCookingHeldItemComponent::OnHeldActorDestroyed(AActor* DestroyedActor)
{
	HeldItemActors.Remove(Cast<AMeropiaCookingItemActor>(DestroyedActor));
	NotifyHeldItemsChanged();
}

void UMeropiaCookingHeldItemComponent::NotifyHeldItemsChanged()
{
	HeldItemActors.RemoveAll([](const TObjectPtr<AMeropiaCookingItemActor>& Item) { return !IsValid(Item); });
	for (AMeropiaCookingItemActor* Item : HeldItemActors)
	{
		Item->OnDestroyed.AddUniqueDynamic(this, &ThisClass::OnHeldActorDestroyed);
	}
	OnHeldItemChanged();
	OnHeldItemChangedNative.Broadcast();
}

AMeropiaCookingItemActor* UMeropiaCookingHeldItemComponent::GetFirstHeldItem()
{
	AMeropiaCookingItemActor* targetActor = nullptr;
	for (int heldItemIndex = 0; heldItemIndex < HeldItemActors.Num(); heldItemIndex++)
	{
		if (!IsValid(HeldItemActors[heldItemIndex])) continue;
		
		// 찾은 아이템 제거
		targetActor = HeldItemActors[heldItemIndex];
		break;
	}		
	
	return targetActor;
}

AMeropiaCookingItemActor* UMeropiaCookingHeldItemComponent::GetLastHeldItem() const
{
	for (int32 heldItemIndex = HeldItemActors.Num() - 1; heldItemIndex >= 0; heldItemIndex--)
	{
		if (IsValid(HeldItemActors[heldItemIndex]))
		{
			return HeldItemActors[heldItemIndex];
		}
	}

	return nullptr;
}

void UMeropiaCookingHeldItemComponent::OnRep_HeldItemActor()
{
	NotifyHeldItemsChanged();
}

void UMeropiaCookingHeldItemComponent::AttachToHand(AMeropiaCookingItemActor* ItemActor) const
{
	if (!IsValid(ItemActor))
	{
		return;
	}

	const AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	USkeletalMeshComponent* HandMesh = OwnerActor->FindComponentByClass<USkeletalMeshComponent>();
	if (!IsValid(HandMesh))
	{
		return;
	}

	// SnapToTargetIncludingScale은 손 소켓의 스케일을 아이템에 그대로 물려줘 BP에서 설정한
	// 아이템 고유 크기가 사라진다(TryPutDown과 동일한 문제). 위치/회전만 소켓에 맞추고,
	// 스케일은 BeginPlay 때 저장해둔 원본 값으로 유지한다.
	ItemActor->AttachToComponent(HandMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HandSocketName);
	ItemActor->SetActorScale3D(ItemActor->GetOriginalItemScale());
}

void UMeropiaCookingHeldItemComponent::DetachFromHand(AMeropiaCookingItemActor* ItemActor) const
{
	if (!IsValid(ItemActor))
	{
		return;
	}

	ItemActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
}
