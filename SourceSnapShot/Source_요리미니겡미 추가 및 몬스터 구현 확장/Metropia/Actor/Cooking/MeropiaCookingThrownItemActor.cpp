#include "MeropiaCookingThrownItemActor.h"

#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"

AMeropiaCookingThrownItemActor::AMeropiaCookingThrownItemActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>("CollisionComponent");
	SetRootComponent(CollisionComponent);
	CollisionComponent->SetSphereRadius(20.f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_ItemTrace, ECR_Overlap);

	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>("ProjectileMovementComponent");
	ProjectileMovementComponent->SetUpdatedComponent(CollisionComponent);
	ProjectileMovementComponent->ProjectileGravityScale = 1.f;
	ProjectileMovementComponent->bShouldBounce = false;
	ProjectileMovementComponent->bAutoActivate = false;
}

void AMeropiaCookingThrownItemActor::BeginPlay()
{
	Super::BeginPlay();
	CollisionComponent->OnComponentBeginOverlap.AddDynamic(this, &AMeropiaCookingThrownItemActor::OnDetectReceiver);
}

void AMeropiaCookingThrownItemActor::LaunchInDirection(const FVector& Direction, float Speed)
{
	ProjectileMovementComponent->Velocity = Direction.GetSafeNormal() * Speed;
	ProjectileMovementComponent->Activate(true);
}

void AMeropiaCookingThrownItemActor::OnDetectReceiver(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor) || !OtherActor->Implements<UMeropiaCookingItemReceiverInterface>())
	{
		return;
	}

	if (IMeropiaCookingItemReceiverInterface::Execute_TryReceiveItem(OtherActor, this))
	{
		ProjectileMovementComponent->Deactivate();
	}
}
