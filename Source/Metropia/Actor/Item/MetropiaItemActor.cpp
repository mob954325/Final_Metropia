#include "MetropiaItemActor.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"

AMetropiaItemActor::AMetropiaItemActor()
{
	PrimaryActorTick.bCanEverTick = true;
	
	ItemComponent = CreateDefaultSubobject<UInv_ItemComponent>("ItemComponent");
}

bool AMetropiaItemActor::TryWorldInteract_Implementation(AActor* Interactor)
{	
	PlayerGetItem(Interactor);
	return true;
}

void AMetropiaItemActor::PlayerGetItem(AActor* Interactor)
{
	if (UMetropiaInventoryControllerComponent* InventoryControllerComponent = UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(Interactor))
	{
		UInv_InventoryComponent* Inventory = GetInventoryComponent(Interactor);
		if (!IsValid(ItemComponent) || !IsValid(Inventory))
		{
			return;
		}

		Inventory->TryAddItem(ItemComponent);
	}	
}

UInv_InventoryComponent*  AMetropiaItemActor::GetInventoryComponent(AActor* Interactor)
{
	if (APlayerController* PlayerController = UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(Interactor))
	{
		return PlayerController->FindComponentByClass<UInv_InventoryComponent>();
	}
	
	return nullptr;
}
