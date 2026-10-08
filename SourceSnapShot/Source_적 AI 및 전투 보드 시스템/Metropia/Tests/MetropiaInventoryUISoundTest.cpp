#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Player/Inv_InventoryControllerComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaInventoryUISoundDispatcherTest,
	"Metropia.Inventory.UISound.Dispatcher",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaInventoryUISoundDispatcherTest::RunTest(const FString& Parameters)
{
	UInv_InventoryControllerComponent* ControllerComponent = NewObject<UInv_InventoryControllerComponent>();
	TestNotNull(TEXT("Inventory controller component can be created."), ControllerComponent);
	if (!ControllerComponent)
	{
		return false;
	}

	int32 RequestCount = 0;
	EInv_UISoundEvent ReceivedEvent = EInv_UISoundEvent::None;
	UObject* ReceivedContext = nullptr;
	ControllerComponent->OnInventoryUISoundRequested.AddLambda(
		[&RequestCount, &ReceivedEvent, &ReceivedContext](const EInv_UISoundEvent SoundEvent, UObject* ContextObject)
		{
			++RequestCount;
			ReceivedEvent = SoundEvent;
			ReceivedContext = ContextObject;
		});

	ControllerComponent->RequestInventoryUISound(EInv_UISoundEvent::ItemPickedUp, ControllerComponent);

	TestEqual(TEXT("One UI sound request is broadcast."), RequestCount, 1);
	TestTrue(
		TEXT("Broadcast contains the requested UI sound event."),
		ReceivedEvent == EInv_UISoundEvent::ItemPickedUp);
	TestTrue(
		TEXT("Broadcast preserves the context object."),
		ReceivedContext == ControllerComponent);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaInventoryUISoundMappingTest,
	"Metropia.Inventory.UISound.Mapping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaInventoryUISoundMappingTest::RunTest(const FString& Parameters)
{
	TestEqual(
		TEXT("Loot menu open maps to the loot interact UI sound."),
		UMetropiaInventoryControllerComponent::GetInventoryUISoundId(EInv_UISoundEvent::LootMenuOpened),
		FName(TEXT("UI_Combat_Interact_Loot")));

	TestEqual(
		TEXT("Item equip maps to the weapon equip SFX."),
		UMetropiaInventoryControllerComponent::GetInventoryUISoundId(EInv_UISoundEvent::ItemEquipped),
		FName(TEXT("SFX_Weapon_Equip")));

	TestEqual(
		TEXT("Item unequip maps to the weapon unequip SFX."),
		UMetropiaInventoryControllerComponent::GetInventoryUISoundId(EInv_UISoundEvent::ItemUnequipped),
		FName(TEXT("SFX_Weapon_UnEquip")));

	TestEqual(
		TEXT("Item pickup maps to the inventory pickup UI sound."),
		UMetropiaInventoryControllerComponent::GetInventoryUISoundId(EInv_UISoundEvent::ItemPickedUp),
		FName(TEXT("UI_Combat_Item_Pickup")));

	TestEqual(
		TEXT("Invalid item placement maps to the invalid placement UI sound."),
		UMetropiaInventoryControllerComponent::GetInventoryUISoundId(EInv_UISoundEvent::ItemPlacementInvalid),
		FName(TEXT("UI_Combat_Item_Invalid")));

	TestEqual(
		TEXT("Item drop maps to the item out UI sound."),
		UMetropiaInventoryControllerComponent::GetInventoryUISoundId(EInv_UISoundEvent::ItemDropped),
		FName(TEXT("UI_Combat_Item_Out")));

	return true;
}

#endif
