#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Components/Combat/CombatDeathEffectController.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "UObject/UnrealType.h"

#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/UI/Battle/Result/BattleResultActivatableWidget.h"

namespace MetropiaBattleIngredientStockTests
{
struct FScopedSession
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	UWorld* World = nullptr;
	AMeropiaCookingPlayerController* Controller = nullptr;
	UMeropiaCookingIngredientStockSubsystem* Stock = nullptr;

	FScopedSession()
	{
		GameInstance->InitializeStandalone();
		World = GameInstance->GetWorld();
		Stock = GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>();
		Controller = World->SpawnActor<AMeropiaCookingPlayerController>();
		Controller->SetAsLocalPlayerController();
		ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
		LocalPlayer->PlayerController = Controller;
		Controller->Player = LocalPlayer;
		World->AddController(Controller);
	}

	~FScopedSession()
	{
		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	void AddItem(const TCHAR* TagName, int32 Count)
	{
		UInv_InventoryComponent* Inventory = Controller->GetPlayerInventoryComponent();
		FInv_ItemManifest Manifest;
		*FindFProperty<FStructProperty>(FInv_ItemManifest::StaticStruct(), TEXT("ItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Manifest) = FGameplayTag::RequestGameplayTag(TagName);
		FInv_StackableFragment Stack;
		Stack.SetStackCount(Count);
		FindFProperty<FIntProperty>(FInv_StackableFragment::StaticStruct(), TEXT("MaxStackSize"))
			->SetPropertyValue_InContainer(&Stack, Count);
		Manifest.GetFragmentsMutable().Add(TInstancedStruct<FInv_ItemFragment>::Make<FInv_StackableFragment>(Stack));
		AActor* Pickup = World->SpawnActor<AActor>();
		UInv_ItemComponent* ItemComponent = NewObject<UInv_ItemComponent>(Pickup);
		Pickup->AddInstanceComponent(ItemComponent);
		ItemComponent->RegisterComponent();
		ItemComponent->InitItemManifest(Manifest);
		Inventory->Server_AddNewItem_Implementation(ItemComponent, Count, 0);
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleStockSuccessTest,
	"Metropia.Cooking.BattleReturn.SuccessConvertsStacksDiscardsNonIngredientsAndDoesNotRepeat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaBattleStockSuccessTest::RunTest(const FString& Parameters)
{
	MetropiaBattleIngredientStockTests::FScopedSession Fixture;
	Fixture.Stock->SetLastBattleSucceeded(true);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Vegetable"), 4);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Meat"), 3);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Ectoplasm"), 2);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Kimbap"), 5);
	TestEqual(TEXT("Four carried entries are present before import"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().Num(), 4);
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Vegetable stack becomes stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 4);
	TestEqual(TEXT("Meat stack becomes stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Meat), 3);
	TestEqual(TEXT("Ectoplasm stack becomes stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Ectoplasm), 2);
	TestTrue(TEXT("All carried items including non-ingredients are removed"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().IsEmpty());
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Repeated import cannot add the same stack twice"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleStockFailureTest,
	"Metropia.Cooking.BattleReturn.FailureDiscardsAllCarriedItemsAndPreservesExistingStock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaBattleStockFailureTest::RunTest(const FString& Parameters)
{
	MetropiaBattleIngredientStockTests::FScopedSession Fixture;
	TestFalse(TEXT("A new session starts without a successful battle"), Fixture.Stock->bLastBattleSucceeded);
	Fixture.Stock->AddStock(EMeropiaCookingIngredientType::Vegetable, 7);
	Fixture.Stock->AddStock(EMeropiaCookingIngredientType::Meat, 8);
	Fixture.Stock->AddStock(EMeropiaCookingIngredientType::Ectoplasm, 9);
	Fixture.Stock->SetLastBattleSucceeded(true);
	Fixture.Stock->SetLastBattleSucceeded(false);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Vegetable"), 4);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Meat"), 3);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Ectoplasm"), 2);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Kimbap"), 5);
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestTrue(TEXT("Failure discards all carried items"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().IsEmpty());
	TestEqual(TEXT("Existing vegetables survive without adding failed loot"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 7);
	TestEqual(TEXT("Existing meat survives without adding failed loot"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Meat), 8);
	TestEqual(TEXT("Existing ectoplasm survives without adding failed loot"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Ectoplasm), 9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleStockResultRecordingTest,
	"Metropia.Cooking.BattleReturn.ResultPanelsOverwritePreviousOutcomeAndReturnToCooking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaBattleStockResultRecordingTest::RunTest(const FString& Parameters)
{
	MetropiaBattleIngredientStockTests::FScopedSession Fixture;
	UClass* SuccessClass = LoadClass<UBattleResultActivatableWidget>(nullptr, TEXT("/Game/Blueprints/UI/Battle/Overlay/WBP_BattleResultMain_Success.WBP_BattleResultMain_Success_C"));
	UClass* FailClass = LoadClass<UBattleResultActivatableWidget>(nullptr, TEXT("/Game/Blueprints/UI/Battle/Overlay/WBP_BattleResultMain_Fail.WBP_BattleResultMain_Fail_C"));
	if (!TestNotNull(TEXT("Success result BP loads"), SuccessClass) || !TestNotNull(TEXT("Failure result BP loads"), FailClass))
	{
		return false;
	}
	UCombatDeathEffectController* Death = NewObject<UCombatDeathEffectController>(Fixture.Controller);
	Fixture.Controller->AddInstanceComponent(Death);
	Death->RegisterComponent();
	FindFProperty<FClassProperty>(Death->GetClass(), TEXT("BattleSuccessResultWidgetClass"))->SetObjectPropertyValue_InContainer(Death, SuccessClass);
	UBattleResultActivatableWidget* Success = NewObject<UBattleResultActivatableWidget>(Fixture.Controller, SuccessClass);
	UBattleResultActivatableWidget* Failure = NewObject<UBattleResultActivatableWidget>(Fixture.Controller, FailClass);
	Success->SetOwningPlayer(Fixture.Controller);
	Failure->SetOwningPlayer(Fixture.Controller);
	Success->RecordBattleOutcome();
	TestTrue(TEXT("Success panel records true"), Fixture.Stock->bLastBattleSucceeded);
	Failure->RecordBattleOutcome();
	TestFalse(TEXT("Failure panel overwrites previous success"), Fixture.Stock->bLastBattleSucceeded);
	Success->RecordBattleOutcome();
	Death->DestroyComponent();
	Failure->RecordBattleOutcome();
	TestFalse(TEXT("Missing controller cannot retain old success"), Fixture.Stock->bLastBattleSucceeded);
	for (UClass* ResultClass : {SuccessClass, FailClass})
	{
		const UBattleResultActivatableWidget* Default = ResultClass->GetDefaultObject<UBattleResultActivatableWidget>();
		const FSoftObjectPtr* Level = FindFProperty<FSoftObjectProperty>(ResultClass, TEXT("ContinueLevel"))->ContainerPtrToValuePtr<FSoftObjectPtr>(Default);
		TestEqual(TEXT("Result panel returns to cooking"), Level->ToSoftObjectPath().ToString(), FString(TEXT("/Game/Levels/CookingLevel.CookingLevel")));
	}
	return true;
}

#endif