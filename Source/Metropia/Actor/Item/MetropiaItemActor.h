/**
 *	@brief		아이템의 베이스가 될 액터입니다
 *	@author		이창진
 *	@todo		지금은 ItemComponent를 직접 세팅하지만, 이후에 Data Asset으로 추가하여 변경해야 함.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaItemActor.generated.h"

class UInv_InventoryComponent;
class UNiagaraComponent;
class UInv_ItemComponent;

UCLASS()
class METROPIA_API AMetropiaItemActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	AMetropiaItemActor();

	UInv_ItemComponent* GetItemComponent() const
	{
		return ItemComponent;
	}
	
	bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
private:
	void PlayerGetItem(AActor* Interactor);
	UInv_InventoryComponent*  GetInventoryComponent(AActor* Interactor);
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInv_ItemComponent> ItemComponent;
};
