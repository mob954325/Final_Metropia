#include "MetropiaSpiderWebTriggerActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyCeilingSpider.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"

AMetropiaSpiderWebTriggerActor::AMetropiaSpiderWebTriggerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	SetRootComponent(TriggerSphere);
	TriggerSphere->SetSphereRadius(150.f);
	TriggerSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerSphere->SetGenerateOverlapEvents(true);

	WebMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WebMesh"));
	WebMesh->SetupAttachment(TriggerSphere);
	WebMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMetropiaSpiderWebTriggerActor::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && TriggerSphere)
	{
		TriggerSphere->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnSphereBeginOverlap);
	}
}

void AMetropiaSpiderWebTriggerActor::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(OtherActor);
	if (!IsValid(Player) || !Player->IsPlayerControlled() ||
		(Player->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Player)))
	{
		return;
	}
	
	
	for (AMetropiaEnemyCeilingSpider* Spider : TargetSpiders)
	{
		if (Spider)
		{
			Spider->ActivateSpider(Player);
		}
	}

	// OnPlayerOverlap.Broadcast(Player);
}