#include "MetropiaDungeonPlacementActor.h"

#include "Components/ArrowComponent.h"

AMetropiaDungeonPlacementActor::AMetropiaDungeonPlacementActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;

	SpawnArrowComponent = CreateDefaultSubobject<UArrowComponent>(TEXT("SpawnArrowComponent"));
	SpawnArrowComponent->SetupAttachment(RootComponent);
}

FVector AMetropiaDungeonPlacementActor::GetPlacementLocation() const
{
	return GetActorLocation();
}

FVector AMetropiaDungeonPlacementActor::GetSpawnLocation() const
{
	FVector Location = IsValid(SpawnArrowComponent)
	? SpawnArrowComponent->GetComponentLocation()
	: GetActorLocation();

	Location.Z += SpawnZOffset;
	return Location;
}

