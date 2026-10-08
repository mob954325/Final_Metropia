/*
* [261001] 컴포넌트 설정 태그로만 닫기 입력 검사 및 추가 닫기 입력 설정 제공
* [260928] 인벤토리 및 루팅 창 보조 닫기 입력 태그 추가
*/
// @date 2026-10-01
// @date 2026-09-28
// 260908 : 인벤토리에 들어가있는 아이템들의 Search Fragment값 설정하는 로직 추가 (BeginPlay 추가)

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

	UPROPERTY(EditDefaultsOnly, Category = "Inventory|Input", meta=(Categories="InputTag"))
	FGameplayTag SecondaryCloseInput;

	// 루팅 대상 유무와 관계없이 열린 인벤토리를 닫는 추가 입력.
	UPROPERTY(EditDefaultsOnly, Category = "Inventory|Input", meta=(Categories="InputTag"))
	FGameplayTag AdditionalCloseInput;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory|Input", meta=(Categories="InputTag"))
	FGameplayTag LootCloseInput;

	static FName GetInventoryUISoundId(EInv_UISoundEvent SoundEvent);

	// 좌상단 체력 포션 아이템을 찾는다. 없으면 nullptr. (UMetropiaHeal	thPotionAbility가 캐스팅 시작 시점에 호출)
	UInv_InventoryItem* FindTopLeftHealthPotionItem();

	// 체력 포션 효과(체력 회복 + 아이템 소모)를 실제로 적용한다. (UMetropiaHealthPotionAbility가 캐스팅 완료 시점에 호출)
	bool ApplyHealthPotion(UInv_InventoryItem* HealthPotionItem);

protected:
	virtual void BeginPlay() override;
	virtual void HandleInventoryUISoundRequested(EInv_UISoundEvent SoundEvent, UObject* ContextObject) override;

private:
	// 플레이어 인벤토리에 아이템이 들어올 때마다 탐색 완료로 표시한다.
	// 플레이어가 자기 물건을 루트 컨테이너에 넣었을 때 미탐색으로 보이는 것을 막는다.
	UFUNCTION()
	void HandleInventoryItemAdded(UInv_InventoryItem* Item);

	// BeginPlay 시점에 이미 들어있던 아이템을 훑는다. 다음 틱에 호출된다.
	void MarkExistingItemsSearched();

	static void MarkItemSearched(UInv_InventoryItem* Item);

	virtual bool CanTraceActorBeInteracted(AActor* Actor) const override;
	bool IsActorInRoutingRange(AActor* Actor) const;
};
