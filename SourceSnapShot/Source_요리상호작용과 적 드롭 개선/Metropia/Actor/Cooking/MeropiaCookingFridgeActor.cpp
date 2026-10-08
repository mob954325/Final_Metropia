#include "MeropiaCookingFridgeActor.h"

#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Player/Inv_InventoryControllerComponent.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

AMeropiaCookingFridgeActor::AMeropiaCookingFridgeActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool AMeropiaCookingFridgeActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	const APawn* InteractorPawn = Cast<APawn>(Interactor);
	if (!IsValid(InteractorPawn))
	{
		return false;
	}

	AController* Controller = InteractorPawn->GetController();
	if (!IsValid(Controller))
	{
		return false;
	}

	UInv_InventoryControllerComponent* InventoryControllerComponent = Controller->FindComponentByClass<UInv_InventoryControllerComponent>();
	if (!IsValid(InventoryControllerComponent))
	{
		return false;
	}
	
	UE_LOG(LogTemp, Error, TEXT("interact the fredgeActor"));

	const UInv_InventoryComponent* PlayerInventoryComponent = Controller->FindComponentByClass<UInv_InventoryComponent>();
	const bool bWasMenuOpen = IsValid(PlayerInventoryComponent) && PlayerInventoryComponent->IsMenuOpen();

	InventoryControllerComponent->ToggleInventory();

	if (!bWasMenuOpen)
	{
		// PlaySFX의 Location 인자는 사운드 라이브러리가 무시하고 2D로 재생한다. 실제 위치를 넣지 않는다.
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_FridgeOpen, FVector::ZeroVector);
	}
	return true;
}
