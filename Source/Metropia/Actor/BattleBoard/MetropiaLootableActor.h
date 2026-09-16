#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaLootableActor.generated.h"

class UMetropiaInteractionIconComponent;
class UInv_InventoryComponent;
struct FDropItemTable;
/**
 * @brief 루트 가능한 엑터 클래스
 * @author 이성호  
 */
UCLASS()
class METROPIA_API AMetropiaLootableActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()
	
public:
	AMetropiaLootableActor();
	virtual void BeginPlay() override;
	
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
	UInv_InventoryComponent* GetInventoryComponent() const;

	static int32 ResolveDropItemCount(const TArray<FDropItemTable>* DropTable, float RandomValue, int32 AvailableItemCount);
	
protected:
	void ApplyInitialItemDropRates();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> RootScene;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> RootMesh;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UInv_InventoryComponent> InventoryComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaInteractionIconComponent> InteractionIconComponent;
	
	bool bIsLooted = false; 
};
