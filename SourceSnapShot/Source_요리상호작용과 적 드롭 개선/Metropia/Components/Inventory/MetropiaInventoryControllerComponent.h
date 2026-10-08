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

	// 인벤토리가 열려있으면 닫고 전투 모드로 되돌린다. (피격 시 등, 입력과 무관하게 강제로 닫아야 할 때 사용)
	UFUNCTION(BlueprintCallable)
	bool CloseInventoryIfOpen();

	bool InputTagPressed(FGameplayTag InputTag);
	bool InputTagReleased(FGameplayTag InputTag);
	bool InputTagHeld(FGameplayTag InputTag);

	static FName GetInventoryUISoundId(EInv_UISoundEvent SoundEvent);

	// 좌상단 체력 포션 아이템을 찾는다. 없으면 nullptr. (UMetropiaHeal	thPotionAbility가 캐스팅 시작 시점에 호출)
	UInv_InventoryItem* FindTopLeftHealthPotionItem();

	// 체력 포션 효과(체력 회복 + 아이템 소모)를 실제로 적용한다. (UMetropiaHealthPotionAbility가 캐스팅 완료 시점에 호출)
	bool ApplyHealthPotion(UInv_InventoryItem* HealthPotionItem);

protected:
	virtual void HandleInventoryUISoundRequested(EInv_UISoundEvent SoundEvent, UObject* ContextObject) override;

private:
	bool IsOpenInventoryInput(FGameplayTag InputTag) const;
	bool IsCloseInventoryInput(FGameplayTag InputTag) const;
	virtual bool CanTraceActorBeInteracted(AActor* Actor) const override;
	bool IsActorInRoutingRange(AActor* Actor) const;
};
