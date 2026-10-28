/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
*/
// @date 2026-10-23
#include "MetropiaItemActor.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"

AMetropiaItemActor::AMetropiaItemActor()
{
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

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
