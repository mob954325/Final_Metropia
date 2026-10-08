#include "MetropiaBattleBoardMapNodeActor.h"

AMetropiaBattleBoardMapNodeActor::AMetropiaBattleBoardMapNodeActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMetropiaBattleBoardMapNodeActor::BeginPlay()
{
	Super::BeginPlay();
}

void AMetropiaBattleBoardMapNodeActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AMetropiaBattleBoardMapNodeActor::SetPlatformActor(AMetropiaBattleBoardPlatformActor* actor)
{
	platformActor = actor;
}

AMetropiaBattleBoardPlatformActor* AMetropiaBattleBoardMapNodeActor::GetPlatformActor()
{
	return platformActor;
}

