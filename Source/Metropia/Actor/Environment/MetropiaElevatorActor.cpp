
#include "MetropiaElevatorActor.h"

#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"


AMetropiaElevatorActor::AMetropiaElevatorActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>("SceneComponent");
	RootComponent = RootSceneComponent;
	
	TriggerSphereComponent = CreateDefaultSubobject<USphereComponent>("TriggerSphereComponent");
	TriggerSphereComponent->SetupAttachment(RootComponent);
}

void AMetropiaElevatorActor::BeginPlay()
{
	Super::BeginPlay();
	
}

bool AMetropiaElevatorActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	OnInteractToElevator.Broadcast();
	return true;
}

void AMetropiaElevatorActor::ChangeToTargetLevel()
{
	if (LevelToOpen.IsNull())
	{
		return;	
	}
	
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, LevelToOpen, true);
}
