#include "MetropiaTrashCanActor.h"

#include "MeropiaCookingItemActor.h"
#include "Components/SphereComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"

AMetropiaTrashCanActor::AMetropiaTrashCanActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>("RootSceneComponent");
	RootComponent = RootSceneComponent;
	
	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>("MainMesh");
	MeshComponent->SetupAttachment(RootComponent);
	
	TriggerSphere = CreateDefaultSubobject<USphereComponent>("TriggerSphere");
	TriggerSphere->SetupAttachment(RootComponent);	
}

void AMetropiaTrashCanActor::BeginPlay()
{
	Super::BeginPlay();
	
}

bool AMetropiaTrashCanActor::TryReceiveItem_Implementation(AActor* ItemActor)
{
	if (!ItemActor)
	{
		return false;
	}
	
	AMeropiaCookingItemActor* TargetItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!TargetItemActor)
	{
		return false;
	}
	
	UWorld* World = GetWorld();
	if(!World)
	{
		return false;
	}
	
	return World->DestroyActor(TargetItemActor);
}

bool AMetropiaTrashCanActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	// 들고 있는 모든 아이템을 제거한다.	
	if (!Interactor)
	{
		return false;
	}
	
	UMeropiaCookingHeldItemComponent* heldComponent = Interactor->GetComponentByClass<UMeropiaCookingHeldItemComponent>();
	if (!heldComponent)
	{
		return false;
	}
		
	TArray<AMeropiaCookingItemActor*> heldItems = heldComponent->GetHeldAllItem();
	for (AMeropiaCookingItemActor* ItemActor : heldItems)
	{
		heldComponent->TryDiscardItem(ItemActor);		
	}
		
	return true;	
}
