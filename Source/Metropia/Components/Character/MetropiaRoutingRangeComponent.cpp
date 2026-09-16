#include "MetropiaRoutingRangeComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "GameFramework/Character.h"

UMetropiaRoutingRangeComponent::UMetropiaRoutingRangeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaRoutingRangeComponent::OnRegister()
{
	Super::OnRegister();

	RefreshRangeDecal();
}

void UMetropiaRoutingRangeComponent::OnUnregister()
{
	if (IsValid(RangeDecalComponent))
	{
		RangeDecalComponent->DestroyComponent();
		RangeDecalComponent = nullptr;
	}

	Super::OnUnregister();
}

#if WITH_EDITOR
void UMetropiaRoutingRangeComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	RoutingRange = FMath::Max(0.f, RoutingRange);
	DecalProjectionDepth = FMath::Max(1.f, DecalProjectionDepth);
	RefreshRangeDecal();
}
#endif

void UMetropiaRoutingRangeComponent::SetRoutingRange(float InRoutingRange)
{
	RoutingRange = FMath::Max(0.f, InRoutingRange);
	RefreshRangeDecal();
}

bool UMetropiaRoutingRangeComponent::IsActorInRoutingRange(const AActor* TargetActor) const
{
	if (!IsValid(TargetActor) || !IsValid(GetOwner()))
	{
		return false;
	}

	FVector BoundsOrigin = TargetActor->GetActorLocation();
	FVector BoundsExtent = FVector::ZeroVector;
	TargetActor->GetActorBounds(false, BoundsOrigin, BoundsExtent);

	const FVector OwnerLocation = GetOwner()->GetActorLocation();
	const FVector ClosestTargetLocation(
		FMath::Clamp(OwnerLocation.X, BoundsOrigin.X - BoundsExtent.X, BoundsOrigin.X + BoundsExtent.X),
		FMath::Clamp(OwnerLocation.Y, BoundsOrigin.Y - BoundsExtent.Y, BoundsOrigin.Y + BoundsExtent.Y),
		OwnerLocation.Z);

	return IsLocationInRoutingRange(ClosestTargetLocation);
}

bool UMetropiaRoutingRangeComponent::IsLocationInRoutingRange(const FVector& TargetLocation) const
{
	const AActor* Owner = GetOwner();
	if (!IsValid(Owner) || RoutingRange <= 0.f)
	{
		return false;
	}

	return FVector::DistSquared2D(Owner->GetActorLocation(), TargetLocation) <= FMath::Square(RoutingRange);
}

bool UMetropiaRoutingRangeComponent::ShouldShowRangeDecal(bool bInShowRangeDecal, bool bHasMaterial, float InRoutingRange)
{
	return bInShowRangeDecal && bHasMaterial && InRoutingRange > 0.f;
}

void UMetropiaRoutingRangeComponent::RefreshRangeDecal()
{
	const bool bVisible = ShouldShowRangeDecal(bShowRangeDecal, IsValid(RangeDecalMaterial), RoutingRange);

	// 보이지 않을 데칼은 만들지 않는다. 이미 만들어져 있다면 아래에서 숨김 처리까지 해야 하므로 반환하지 않는다.
	if (!bVisible && !IsValid(RangeDecalComponent))
	{
		return;
	}

	CreateRangeDecal();
	if (!IsValid(RangeDecalComponent))
	{
		return;
	}

	RangeDecalComponent->SetHiddenInGame(!bVisible);
	RangeDecalComponent->SetVisibility(bVisible, true);
	RangeDecalComponent->SetDecalMaterial(RangeDecalMaterial);
	RangeDecalComponent->DecalSize = FVector(DecalProjectionDepth, RoutingRange * 2.f, RoutingRange * 2.f);
	RangeDecalComponent->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	RangeDecalComponent->SetRelativeLocation(GetDecalRelativeLocation());
}

void UMetropiaRoutingRangeComponent::CreateRangeDecal()
{
	if (IsValid(RangeDecalComponent))
	{
		return;
	}

	AActor* Owner = GetOwner();
	USceneComponent* RootComponent = IsValid(Owner) ? Owner->GetRootComponent() : nullptr;
	if (!IsValid(RootComponent))
	{
		return;
	}

	RangeDecalComponent = NewObject<UDecalComponent>(Owner, TEXT("RoutingRangeDecal"));
	RangeDecalComponent->SetupAttachment(RootComponent);
	RangeDecalComponent->RegisterComponent();
}

FVector UMetropiaRoutingRangeComponent::GetDecalRelativeLocation() const
{
	float RelativeZ = DecalHeightOffset;
	const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* CapsuleComponent = IsValid(OwnerCharacter) ? OwnerCharacter->GetCapsuleComponent() : nullptr;
	if (IsValid(CapsuleComponent))
	{
		RelativeZ = -CapsuleComponent->GetScaledCapsuleHalfHeight() + DecalHeightOffset;
	}

	return FVector(0.f, 0.f, RelativeZ);
}
