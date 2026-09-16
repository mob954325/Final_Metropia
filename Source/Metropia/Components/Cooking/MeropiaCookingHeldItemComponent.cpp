#include "MeropiaCookingHeldItemComponent.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Components/SkeletalMeshComponent.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"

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
	if (IsFull() || !IsValid(CookingItemActor))
	{
		return false;
	}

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
	HeldItemActors.Remove(PutDownActor); // 배열에서 제거	
	
	// todo 
	// PutDownActor를 스폰한다.
	
	//DetachFromHand(PutDownActor);
	//if (IsValid(PutDownActor))
	//{
	//	// TargetTransform은 CuttingBoard/Stove 등 받는 액터의 트랜스폼을 그대로 넘겨받는
	//	// 경우가 많다. SetActorTransform으로 스케일까지 그대로 적용하면 아이템 BP에서
	//	// 설정한 고유 크기가 받는 액터의 스케일로 덮어써진다. 위치/회전만 적용하고
	//	// 스케일은 BeginPlay 때 저장해둔 아이템 원본 값으로 복원한다.
	//	PutDownActor->SetActorLocationAndRotation(TargetTransform.GetLocation(), TargetTransform.GetRotation());
	//	PutDownActor->SetActorScale3D(PutDownActor->GetOriginalItemScale());
	//}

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
	
	// 아이템을 플레이어의 앞으로 이동
	FVector spawnLocation = AvatarLocation + Direction * 5.f;
	PutDownActor->SetActorLocation(spawnLocation);
	
	HeldItemActors.Remove(PutDownActor);
	// DetachFromHand(PutDownActor);
	if (!PutDownActor->Launch(Direction, Speed))
	{
		// AttachToHand(PutDownActor);
		HeldItemActors.Add(PutDownActor);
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
	return !HeldItemActors.IsEmpty();
}

bool UMeropiaCookingHeldItemComponent::IsFull() const
{
	return HeldItemActors.Num() >= MaxHeldCount;
}

void UMeropiaCookingHeldItemComponent::ClearHeldItems()
{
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

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = OwnerActor;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMeropiaCookingItemActor* SpawnedItem = 
			World->SpawnActor<AMeropiaCookingItemActor>(
			ItemActorClass,
			OwnerActor->GetActorTransform(),
			SpawnParameters);

	if (!IsValid(SpawnedItem))
	{
		return false;
	}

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
	if (!IsValid(OwnerActor) || !OwnerActor->HasAuthority() || !IsValid(ItemActor))
	{
		return false;
	}
	
	HeldItemActors.Remove(ItemActor);
	ItemActor->Destroy();	
	NotifyHeldItemsChanged();	
	
	return true;
}

AMeropiaCookingItemActor* UMeropiaCookingHeldItemComponent::GetHeldItem(int32 index) const
{
	return HeldItemActors.IsValidIndex(index) ? HeldItemActors[index] : nullptr;
}

void UMeropiaCookingHeldItemComponent::NotifyHeldItemsChanged()
{
	OnHeldItemChanged();
	OnHeldItemChangedNative.Broadcast();
}

AMeropiaCookingItemActor* UMeropiaCookingHeldItemComponent::GetFirstHeldItem()
{
	AMeropiaCookingItemActor* targetActor = nullptr;
	for (int heldItemIndex = 0; heldItemIndex < HeldItemActors.Num(); heldItemIndex++)
	{
		if (!HeldItemActors[heldItemIndex]) continue;
		
		// 찾은 아이템 제거
		targetActor = HeldItemActors[heldItemIndex];
		break;
	}		
	
	return targetActor;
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
