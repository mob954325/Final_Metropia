#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Player/Inv_InventoryControllerComponent.h"
#include "MetropiaInventoryControllerComponent.generated.h"

enum class EMetropiaPlayerControllerState : uint8;
class UInv_InventoryItem;

/**
 * Metropia 프로젝트 전용 인벤토리 입력 컴포넌트.
 * 플러그인은 일반 인벤토리 기능만 알고, 프로젝트 입력 규칙은 여기서 처리한다.
 */
UCLASS(ClassGroup=(Inventory), meta=(BlueprintSpawnableComponent), Blueprintable)
class METROPIA_API UMetropiaInventoryControllerComponent : public UInv_InventoryControllerComponent
{
	GENERATED_BODY()

public:
	UMetropiaInventoryControllerComponent();

	virtual bool PrimaryInteract() override;
	virtual void OpenLootMenu(UInv_InventoryComponent* LootInventoryComponent) override;
	
	UFUNCTION(BlueprintCallable)
	bool CloseInventoryWidget(FGameplayTag InputTag, bool& bValue);
	bool InputTagPressed(FGameplayTag InputTag);
	bool InputTagReleased(FGameplayTag InputTag);
	bool InputTagHeld(FGameplayTag InputTag);

	static FName GetInventoryUISoundId(EInv_UISoundEvent SoundEvent);

protected:
	virtual void HandleInventoryUISoundRequested(EInv_UISoundEvent SoundEvent, UObject* ContextObject) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Inventory|Input", meta=(Categories="InputTag"))
	FGameplayTag HealthInteractInputTag;

	bool IsOpenInventoryInput(FGameplayTag InputTag) const;
	bool IsCloseInventoryInput(FGameplayTag InputTag) const;
	bool TryUseHealthPotion();

	UFUNCTION(Server, Reliable)
	void Server_UseHealthPotion(UInv_InventoryItem* HealthPotionItem);

	UInv_InventoryItem* FindTopLeftHealthPotionItem();
	bool ApplyHealthPotion(UInv_InventoryItem* HealthPotionItem);
	virtual bool CanTraceActorBeInteracted(AActor* Actor) const override;
	bool IsActorInRoutingRange(AActor* Actor) const;
};
