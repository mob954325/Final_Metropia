#include "MeropiaScreenDoorActor.h"

AMeropiaScreenDoorActor::AMeropiaScreenDoorActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMeropiaScreenDoorActor::BeginPlay()
{
	Super::BeginPlay();	
}

void AMeropiaScreenDoorActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

bool AMeropiaScreenDoorActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	UE_LOG(LogTemp, Display, TEXT("MeropiaScreenDoorActor::TryWorldInteract_Implementation : interact"));
	
	return true;
}

