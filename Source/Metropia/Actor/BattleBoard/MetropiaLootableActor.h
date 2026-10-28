/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
*/
// @date 2026-10-23
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaLootableActor.generated.h"

class UQuestInteractionComponent;

class USphereComponent;
class UMetropiaInteractionIconComponent;
class UInv_InventoryComponent;
class UInv_InventoryItem;
class UTexture2D;
class UBoxComponent;
class UPrimitiveComponent;
struct FDropItemTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FMetropiaItemAcquired, FText, ItemName, int32, Count, UTexture2D*, Icon);
/**
 * @brief 루트 가능한 엑터 클래스
 * @author 이성호  
 */
UCLASS()
class METROPIA_API AMetropiaLootableActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()
	
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;

	AMetropiaLootableActor();
	virtual void BeginPlay() override;

	UPROPERTY(BlueprintAssignable, Category="Loot")
	FMetropiaItemAcquired OnItemAcquired;
	
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
	UInv_InventoryComponent* GetInventoryComponent() const;

	static int32 ResolveDropItemCount(const TArray<FDropItemTable>* DropTable, float RandomValue, int32 AvailableItemCount);
	
protected:
	void ApplyInitialItemDropRates();
	void TryAutoPickup();
	void BeginAutoPickupAfterDelay();
	void DestroyIfEmpty();

	UFUNCTION()
	void OnPickupBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnPickupEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void OnLootItemAdded(UInv_InventoryItem* Item);

	UFUNCTION()
	void OnLootItemRemoved(UInv_InventoryItem* Item);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> RootScene;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> RootMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<USphereComponent> PickupTrigger;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components")
	TObjectPtr<UInv_InventoryComponent> InventoryComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaInteractionIconComponent> InteractionIconComponent;
	
	bool bIsLooted = false; 
	TWeakObjectPtr<UInv_InventoryItem> PendingPickupItem;
	FTimerHandle PickupDelayTimerHandle;
	FTimerHandle LootEmptyCheckTimerHandle;
	FTimerHandle PickupRetryTimerHandle;
	bool bPickupDelayElapsed = false;
	float LastPickupOverlapTime = 0.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Components|PickUp")
	float PickUpDelayTime = 0.01f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Components|Interact")
	bool bCanInteraction = true;

	// false이면 인벤토리가 비어도 액터를 제거하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Components|Loot")
	bool bDestroyWhenEmpty = true;
};
