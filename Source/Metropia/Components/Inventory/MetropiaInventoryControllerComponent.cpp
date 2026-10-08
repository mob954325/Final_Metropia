/*
* [261001] 하드코딩 태그 대체 제거 및 설정 기반 추가 닫기 입력 처리
* [261001] 토글 잠금을 유지하며 공통 닫기 경로 사용
* [260928] 닫기 입력 태그가 비어 있을 때 인벤토리 기본 태그 사용
* [260928] 열린 인벤토리와 루팅 창의 보조 닫기 입력 처리
*/
// @date 2026-10-01
// @date 2026-09-28
#include "MetropiaInventoryControllerComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Items/Fragments/MetropiaItemSearchFragment.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "TimerManager.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Widgets/Inventory/Spatial/Inv_SpatialInventory.h"

UMetropiaInventoryControllerComponent::UMetropiaInventoryControllerComponent()
{
	SetIsReplicatedByDefault(true);
}

/**
 * @brief	플레이어 인벤토리에 들어오는 아이템을 탐색 완료로 표시하기 위한 바인딩
 *			(Grid_Equippables / Grid_Consumables / Grid_Craftables)가 있지만,
 *			인벤토리 컴포넌트는 하나이고 아이템이 들어오는 모든 경로가 여기를 거친다.
 */
void UMetropiaInventoryControllerComponent::BeginPlay()
{
	Super::BeginPlay();

	UInv_InventoryComponent* Inventory = GetInventoryComponent();
	if (!IsValid(Inventory))
	{
		return;
	}

	Inventory->OnItemAdded.AddUniqueDynamic(this, &ThisClass::HandleInventoryItemAdded);
	
	// 첫 틱에서 아이템이 추가되어있지 않으니 다음틱에 실행한다.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &ThisClass::MarkExistingItemsSearched);
	}
}

void UMetropiaInventoryControllerComponent::MarkExistingItemsSearched()
{
	UInv_InventoryComponent* Inventory = GetInventoryComponent();
	if (!IsValid(Inventory))
	{
		return;
	}

	for (UInv_InventoryItem* Item : Inventory->GetAllItems())
	{
		MarkItemSearched(Item);
	}
}

void UMetropiaInventoryControllerComponent::HandleInventoryItemAdded(UInv_InventoryItem* Item)
{
	MarkItemSearched(Item);
}

void UMetropiaInventoryControllerComponent::MarkItemSearched(UInv_InventoryItem* Item)
{
	if (!IsValid(Item))
	{
		return;
	}
	
	if (FMetropiaItemSearchFragment* Fragment =
		Item->GetItemManifestMutable().GetFragmentOfTypeMutable<FMetropiaItemSearchFragment>())
	{
		Fragment->SetSearched(true);
	}
}

/**
 * @brief	아이템을 클릭했을 때 실행될 함수
 * @details	입력을 변경해야함. 자식 클래스에서 만들자.
 * @return 
 *			true	: 아이템을 인벤토리에 추가함
 *			false	: 아이템 추가가 아닌 다른 작업을 수행함 
 */
bool UMetropiaInventoryControllerComponent::PrimaryInteract()
{
	Super::PrimaryInteract();

	if (!ThisActor.IsValid())
	{
		return false;
	}

	if (!IsActorInRoutingRange(ThisActor.Get()))
	{
		return false;
	}

	UInv_InventoryComponent* Inventory = GetInventoryComponent();
	UInv_ItemComponent* ItemComp = ThisActor->FindComponentByClass<UInv_ItemComponent>();
	if (!IsValid(ItemComp) || !IsValid(Inventory))
	{
		return false;
	}

	Inventory->TryAddItem(ItemComp);
	return true;
}

void UMetropiaInventoryControllerComponent::OpenLootMenu(UInv_InventoryComponent* LootInventoryComponent)
{
	Super::OpenLootMenu(LootInventoryComponent);
	// 인풋 설정
	if (AMetropiaPlayerController* MetropiaPlayerController = UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(this))
	{
		MetropiaPlayerController->SetInventoryToggleLocked(false);
		MetropiaPlayerController->ChangePlayerControllerIMC(EMetropiaPlayerControllerState::EInventory);
		MetropiaPlayerController->ChangePlayerControllerState(EMetropiaPlayerControllerState::EInventory);
	}
}

bool UMetropiaInventoryControllerComponent::CloseInventoryWidget(FGameplayTag InputTag, bool& bValue)
{
	if (ToggleInventoryInputTag.IsValid() && InputTag.MatchesTagExact(ToggleInventoryInputTag))
	{
		AMetropiaPlayerController* MetropiaPlayerController = UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(this);
		if (MetropiaPlayerController && MetropiaPlayerController->GetInventoryToggleLocked())
		{
			bValue = false;
			return true;
		}

		bValue = CloseInventoryIfOpen();
		if (MetropiaPlayerController && bValue)
		{
			MetropiaPlayerController->SetInventoryToggleLocked(true);
		}
		return true;
	}
	return false;
}

bool UMetropiaInventoryControllerComponent::CloseInventoryIfOpen()
{
	UInv_InventoryComponent* Inventory = GetInventoryComponent();
	if (!IsValid(Inventory) || !Inventory->IsMenuOpen())
	{
		return false;
	}

	ToggleInventory();

	if (AMetropiaPlayerController* MetropiaPlayerController = UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(this))
	{
		MetropiaPlayerController->ChangePlayerControllerIMC(EMetropiaPlayerControllerState::ECombat);
		MetropiaPlayerController->ChangePlayerControllerState(EMetropiaPlayerControllerState::ECombat);
	}

	return true;
}

bool UMetropiaInventoryControllerComponent::InputTagPressed(FGameplayTag InputTag)
{
	// 인벤토리 토글 (2026 06 05 : 이창진)
	// 인벤토리 -> 전투
	bool bValue = false;
	if (CloseInventoryWidget(InputTag, bValue)) return bValue;

	if (UInv_InventoryComponent* Inventory = GetInventoryComponent();
		IsValid(Inventory) && Inventory->IsMenuOpen())
	{
		const bool bSecondaryClose = SecondaryCloseInput.IsValid() && InputTag.MatchesTagExact(SecondaryCloseInput);
		const bool bAdditionalClose = AdditionalCloseInput.IsValid() && InputTag.MatchesTagExact(AdditionalCloseInput);
		const bool bLootClose = CurrentLootInventoryComponent.IsValid() &&
			LootCloseInput.IsValid() && InputTag.MatchesTagExact(LootCloseInput);
		if (bSecondaryClose || bAdditionalClose || bLootClose)
		{
			return CloseInventoryIfOpen();
		}
	}

	return Super::InputTagPressed(InputTag);
}

bool UMetropiaInventoryControllerComponent::InputTagReleased(FGameplayTag InputTag)
{
	return Super::InputTagReleased(InputTag);
}

bool UMetropiaInventoryControllerComponent::InputTagHeld(FGameplayTag InputTag)
{
	return Super::InputTagHeld(InputTag);
}

void UMetropiaInventoryControllerComponent::HandleInventoryUISoundRequested(
	EInv_UISoundEvent SoundEvent,
	UObject* ContextObject)
{
	const FName SoundId = GetInventoryUISoundId(SoundEvent);
	if (SoundId.IsNone())
	{
		return;
	}

	UMetropiaSoundFunctionLibrary::PlayUISound(
		IsValid(ContextObject) ? ContextObject : this,
		SoundId);
}

FName UMetropiaInventoryControllerComponent::GetInventoryUISoundId(EInv_UISoundEvent SoundEvent)
{
	switch (SoundEvent)
	{
	case EInv_UISoundEvent::LootMenuOpened:
		return FName(TEXT("UI_Combat_Interact_Loot"));
	case EInv_UISoundEvent::ItemEquipped:
		return FName(TEXT("UI_Weapon_Equip"));
	case EInv_UISoundEvent::ItemUnequipped:
		return FName(TEXT("UI_Weapon_UnEquip"));
	case EInv_UISoundEvent::ItemPickedUp:
		return FName(TEXT("UI_Combat_Item_Pickup"));
	case EInv_UISoundEvent::ItemPlacementInvalid:
		return FName(TEXT("UI_Combat_Item_Invalid"));
	case EInv_UISoundEvent::ItemDropped:
		return FName(TEXT("UI_Combat_Item_Out"));
	case EInv_UISoundEvent::None:
	default:
		return NAME_None;
	}
}

UInv_InventoryItem* UMetropiaInventoryControllerComponent::FindTopLeftHealthPotionItem()
{
	UInv_InventoryComponent* Inventory = GetInventoryComponent();
	if (!IsValid(Inventory))
	{
		return nullptr;
	}

	if (UInv_SpatialInventory* SpatialInventory = Cast<UInv_SpatialInventory>(Inventory->GetInventoryMenu()))
	{
		if (UInv_InventoryItem* HealthPotionItem = SpatialInventory->FindTopLeftHealthPotionItem())
		{
			return HealthPotionItem;
		}
	}

	for (UInv_InventoryItem* InventoryItem : Inventory->GetAllItems())
	{
		if (IsValid(InventoryItem) && InventoryItem->GetItemManifest().GetFragmentOfType<FInv_HealthPotionFragment>())
		{
			return InventoryItem;
		}
	}

	return nullptr;
}

bool UMetropiaInventoryControllerComponent::ApplyHealthPotion(UInv_InventoryItem* HealthPotionItem)
{
	UInv_InventoryComponent* Inventory = GetInventoryComponent();
	if (!IsValid(Inventory) || !IsValid(HealthPotionItem) || !Inventory->ContainsItem(HealthPotionItem))
	{
		return false;
	}

	const FInv_HealthPotionFragment* HealthPotionFragment = HealthPotionItem->GetItemManifest().GetFragmentOfType<FInv_HealthPotionFragment>();
	if (!HealthPotionFragment || HealthPotionFragment->GetValue() <= 0.f)
	{
		return false;
	}

	APlayerController* PlayerController = GetOwningPlayerController();
	APawn* Pawn = IsValid(PlayerController) ? PlayerController->GetPawn() : nullptr;
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Pawn);
	if (!IsValid(AbilitySystemComponent))
	{
		return false;
	}

	const FGameplayAttribute HealthAttribute = UMetropiaAttributeSet::GetHealthAttribute();
	const float CurrentHealth = AbilitySystemComponent->GetNumericAttribute(HealthAttribute);
	const float MaxHealth = AbilitySystemComponent->GetNumericAttribute(UMetropiaAttributeSet::GetMaxHealthAttribute());
	if (MaxHealth <= 0.f || CurrentHealth >= MaxHealth)
	{
		return false;
	}

	const float NewHealth = FMath::Clamp(CurrentHealth + HealthPotionFragment->GetValue(), 0.f, MaxHealth);
	if (NewHealth <= CurrentHealth)
	{
		return false;
	}

	AbilitySystemComponent->SetNumericAttributeBase(HealthAttribute, NewHealth);
	Inventory->Server_ConsumeItem(HealthPotionItem);
	return true;
}

bool UMetropiaInventoryControllerComponent::CanTraceActorBeInteracted(AActor* Actor) const
{
	return Super::CanTraceActorBeInteracted(Actor) && IsActorInRoutingRange(Actor);
}

bool UMetropiaInventoryControllerComponent::IsActorInRoutingRange(AActor* Actor) const
{
	if (!IsValid(Actor))
	{
		return false;
	}

	const APlayerController* PlayerController = GetOwningPlayerController();
	AMetropiaCharacter* MetropiaCharacter = PlayerController ? Cast<AMetropiaCharacter>(PlayerController->GetPawn()) : nullptr;
	const UMetropiaRoutingRangeComponent* RoutingRange = IsValid(MetropiaCharacter)
		? MetropiaCharacter->FindComponentByClass<UMetropiaRoutingRangeComponent>()
		: nullptr;

	return !IsValid(RoutingRange) || RoutingRange->IsActorInRoutingRange(Actor);
}

