#include "MetropiaLootableActor.h"

#include "Metropia/Components/Character/Enemy/MetropiaEnemyInteractionIconComponent.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"

AMetropiaLootableActor::AMetropiaLootableActor()
{
	RootScene = CreateDefaultSubobject<USceneComponent>("RootSceneComponent");
	SetRootComponent(RootScene);
	
	RootMesh = CreateDefaultSubobject<UStaticMeshComponent>("RootMeshComponent");
	RootMesh->SetupAttachment(RootComponent);	
	if (RootMesh)
	{
		RootMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		RootMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);		
	}
	
	InventoryComponent = CreateDefaultSubobject<UInv_InventoryComponent>("InventoryComponent");
	InteractionIconComponent = CreateDefaultSubobject<UMetropiaEnemyInteractionIconComponent>("InteractionIconComponent"); 
}

void AMetropiaLootableActor::BeginPlay()
{
	Super::BeginPlay();
	if (InteractionIconComponent)
	{
		InteractionIconComponent->SetInteractionAvailable(true);		
	}
}

bool AMetropiaLootableActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if(InteractionIconComponent && !bIsLooted)
	{
		bIsLooted = true;		
		InteractionIconComponent->SetLooted(true);
		// todo 모든 아이템이 파밍되었으면 바꾸게 변경하기
	}
	
	if (!Interactor)
	{
		return false;
	}
	
	if (!IsValid(InventoryComponent))
	{
		return false;
	}
	
	// 루트 아이템 UI 열기
	UMetropiaInventoryControllerComponent* InventoryController = UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(Interactor);
	if (!IsValid(InventoryController))
	{
		return false;
	}

	InventoryController->OpenLootMenu(InventoryComponent);
	
	return true;
}
