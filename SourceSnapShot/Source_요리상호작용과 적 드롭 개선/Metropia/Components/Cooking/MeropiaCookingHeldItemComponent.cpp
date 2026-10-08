#include "MeropiaCookingHeldItemComponent.h"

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
	DOREPLIFETIME(UMeropiaCookingHeldItemComponent, HeldItemActor);
}

bool UMeropiaCookingHeldItemComponent::TryPickUp(AActor* WorldItemActor)
{
	const AActor* OwnerActor = GetOwner();
	if (IsValid(OwnerActor) && !OwnerActor->HasAuthority())
	{
		return false;
	}

	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(WorldItemActor);
	if (IsHolding() || !IsValid(CookingItemActor))
	{
		return false;
	}

	CookingItemActor->SetPhysicsEnabled(false);
	HeldItemActor = CookingItemActor;
	AttachToHand(CookingItemActor);
	OnRep_HeldItemActor();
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

	AMeropiaCookingItemActor* PutDownActor = HeldItemActor;
	DetachFromHand(PutDownActor);
	if (IsValid(PutDownActor))
	{
		// TargetTransform은 CuttingBoard/Stove 등 받는 액터의 트랜스폼을 그대로 넘겨받는
		// 경우가 많다. SetActorTransform으로 스케일까지 그대로 적용하면 아이템 BP에서
		// 설정한 고유 크기가 받는 액터의 스케일로 덮어써진다. 위치/회전만 적용하고
		// 스케일은 BeginPlay 때 저장해둔 아이템 원본 값으로 복원한다.
		PutDownActor->SetActorLocationAndRotation(TargetTransform.GetLocation(), TargetTransform.GetRotation());
		PutDownActor->SetActorScale3D(PutDownActor->GetOriginalItemScale());
	}

	HeldItemActor = nullptr;
	OnRep_HeldItemActor();
	return PutDownActor;
}

bool UMeropiaCookingHeldItemComponent::TryThrow(const FVector& Direction, float Speed)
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

	AMeropiaCookingItemActor* ThrownActor = HeldItemActor;
	DetachFromHand(ThrownActor);
	if (!ThrownActor->Launch(Direction, Speed))
	{
		AttachToHand(ThrownActor);
		return false;
	}

	HeldItemActor = nullptr;
	OnRep_HeldItemActor();
	return true;
}

bool UMeropiaCookingHeldItemComponent::IsHolding() const
{
	return IsValid(HeldItemActor);
}

void UMeropiaCookingHeldItemComponent::OnRep_HeldItemActor()
{
	OnHeldItemChanged(HeldItemActor);
	OnHeldItemChangedNative.Broadcast(HeldItemActor);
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
