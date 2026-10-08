#include "BusinessStorageFunctionLibrary.h"
#include "BusinessStorageController.h"

#include "Blueprint/UserWidget.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessItemWrapperBase.h"

// 경영 창고 컨트롤러 불러오는 함수
UBusinessStorageController* UBusinessStorageFunctionLibrary::GetStorageController(UObject* ContextObject,
	bool& Check)
{
	Check = false;

	APlayerController* OwningPlayer = ResolvePlayerController(ContextObject);
	if (!IsValid(OwningPlayer))
	{
		return nullptr;
	}

	if (auto Controller = OwningPlayer->GetComponentByClass<UBusinessStorageController>())
	{
		if (IsValid(Controller))
		{
			Check = true;
			return Controller;
		}
	}

	return nullptr;
}

void UBusinessStorageFunctionLibrary::GetPlayerInventoryItemWrappers(
	UObject* ContextObject,
	TArray<UBusinessItemWrapperBase*>& OutItemWrappers,
	bool& Check)
{
	OutItemWrappers.Reset();
	Check = false;

	APlayerController* OwningPlayer = ResolvePlayerController(ContextObject);
	if (!IsValid(OwningPlayer))
	{
		return;
	}

	UBusinessStorageController* StorageController = OwningPlayer->GetComponentByClass<UBusinessStorageController>();
	UInv_InventoryComponent* PlayerInventoryComponent = OwningPlayer->GetComponentByClass<UInv_InventoryComponent>();
	if (!IsValid(StorageController) || !IsValid(PlayerInventoryComponent))
	{
		return;
	}

	StorageController->GetPlayerInventoryItemWrappers(PlayerInventoryComponent, ContextObject, OutItemWrappers);
	Check = true;
}

APlayerController* UBusinessStorageFunctionLibrary::ResolvePlayerController(UObject* ContextObject)
{
	if (!IsValid(ContextObject))
	{
		return nullptr;
	}

	if (APlayerController* PlayerController = Cast<APlayerController>(ContextObject))
	{
		return PlayerController;
	}

	if (UUserWidget* UserWidget = Cast<UUserWidget>(ContextObject))
	{
		return UserWidget->GetOwningPlayer();
	}

	if (UActorComponent* ActorComponent = Cast<UActorComponent>(ContextObject))
	{
		return ResolvePlayerController(ActorComponent->GetOwner());
	}

	if (APawn* Pawn = Cast<APawn>(ContextObject))
	{
		return Cast<APlayerController>(Pawn->GetController());
	}

	if (AActor* Actor = Cast<AActor>(ContextObject))
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(Actor->GetOwner()))
		{
			return PlayerController;
		}

		if (APawn* OwnerPawn = Cast<APawn>(Actor->GetOwner()))
		{
			return Cast<APlayerController>(OwnerPawn->GetController());
		}

		if (APlayerController* InstigatorController = Cast<APlayerController>(Actor->GetInstigatorController()))
		{
			return InstigatorController;
		}
	}

	return UGameplayStatics::GetPlayerController(ContextObject, 0);
}
