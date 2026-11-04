#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Inv_InventoryItem.h"
#include "Widgets/Inventory/GridSlots/Inv_GridSlot.h"
#include "Widgets/Inventory/Spatial/Inv_InventoryGrid.h"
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
	AMeropiaCookingGameMode* GameMode = nullptr;
	UMetropiaGameProgressSubsystem* Progress = nullptr;

	FScopedSession(bool bCreateGameMode = true)
	{
		GameInstance->InitializeStandalone();
		World = GameInstance->GetWorld();
		Progress = GameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>();
		if (bCreateGameMode)
		{
			CreateGameMode();
		}
		Stock = GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>();
		Controller = World->SpawnActor<AMeropiaCookingPlayerController>();
		Controller->SetAsLocalPlayerController();
		ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
		LocalPlayer->PlayerController = Controller;
		Controller->Player = LocalPlayer;
		World->AddController(Controller);
		// 재료 BP 맵이 비면 변환 자체가 건너뛰어지므로 기본 픽스처는 실제 재료 BP로 채워 둔다.
		FillIngredientBlueprints();
	}

	// 컨트롤러의 재료 BP 맵(IngredientByItemActor)을 주어진 항목으로 통째로 교체한다.
	void SetIngredientMap(const TArray<TPair<UClass*, EMeropiaCookingIngredientType>>& Entries)
	{
		const FMapProperty* MapProperty = FindFProperty<FMapProperty>(
			AMeropiaCookingPlayerController::StaticClass(), TEXT("IngredientByItemActor"));
		check(MapProperty);
		FScriptMapHelper Map(MapProperty, MapProperty->ContainerPtrToValuePtr<void>(Controller));
		Map.EmptyValues();
		for (const TPair<UClass*, EMeropiaCookingIngredientType>& Entry : Entries)
		{
			const int32 Index = Map.AddDefaultValue_Invalid_NeedsRehash();
			CastFieldChecked<FClassProperty>(MapProperty->KeyProp)->SetObjectPropertyValue(Map.GetKeyPtr(Index), Entry.Key);
			// enum class UENUM 값은 FEnumProperty이고, 실제 값은 내부 정수 프로퍼티에 쓴다.
			CastFieldChecked<FEnumProperty>(MapProperty->ValueProp)->GetUnderlyingProperty()->SetIntPropertyValue(
				Map.GetValuePtr(Index), static_cast<uint64>(Entry.Value));
		}
		Map.Rehash();
	}

	// BP_ITEM_022/025는 야채, 023/026은 엑토플라즘, 024는 고기로 지정한다(BP_CookingPlayerController 설정과 같다).
	void FillIngredientBlueprints()
	{
		const TPair<int32, EMeropiaCookingIngredientType> Ingredients[] = {
			{22, EMeropiaCookingIngredientType::Vegetable},
			{25, EMeropiaCookingIngredientType::Vegetable},
			{23, EMeropiaCookingIngredientType::Ectoplasm},
			{26, EMeropiaCookingIngredientType::Ectoplasm},
			{24, EMeropiaCookingIngredientType::Meat}
		};
		TArray<TPair<UClass*, EMeropiaCookingIngredientType>> Entries;
		for (const TPair<int32, EMeropiaCookingIngredientType>& Ingredient : Ingredients)
		{
			const FString AssetName = FString::Printf(TEXT("BP_ITEM_%03d"), Ingredient.Key);
			UClass* ItemClass = LoadClass<AMetropiaItemActor>(nullptr,
				*FString::Printf(TEXT("/Game/Blueprints/Inventory/%s.%s_C"), *AssetName, *AssetName));
			if (ensureMsgf(ItemClass, TEXT("%s failed to load for the ingredient map."), *AssetName))
			{
				Entries.Emplace(ItemClass, Ingredient.Value);
			}
		}
		SetIngredientMap(Entries);
	}

	~FScopedSession()
	{
		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	void CreateGameMode()
	{
		World->GetWorldSettings()->DefaultGameMode = AMeropiaCookingGameMode::StaticClass();
		World->SetGameMode(FURL());
		GameMode = World->GetAuthGameMode<AMeropiaCookingGameMode>();
	}

	void AddItem(const TCHAR* TagName, int32 Count, bool bStackable = true, FName ItemId = NAME_None)
	{
		UInv_InventoryComponent* Inventory = Controller->GetPlayerInventoryComponent();
		FInv_ItemManifest Manifest;
		*FindFProperty<FStructProperty>(FInv_ItemManifest::StaticStruct(), TEXT("ItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Manifest) = FGameplayTag::RequestGameplayTag(TagName);
		if (!ItemId.IsNone())
		{
			FInv_ItemIdentityFragment Identity;
			FindFProperty<FNameProperty>(FInv_ItemIdentityFragment::StaticStruct(), TEXT("ItemId"))
				->SetPropertyValue_InContainer(&Identity, ItemId);
			Manifest.GetFragmentsMutable().Add(TInstancedStruct<FInv_ItemFragment>::Make<FInv_ItemIdentityFragment>(Identity));
		}
		if (bStackable)
		{
			FInv_StackableFragment Stack;
			Stack.SetStackCount(Count);
			FindFProperty<FIntProperty>(FInv_StackableFragment::StaticStruct(), TEXT("MaxStackSize"))
				->SetPropertyValue_InContainer(&Stack, FMath::Max(1, Count));
			Manifest.GetFragmentsMutable().Add(TInstancedStruct<FInv_ItemFragment>::Make<FInv_StackableFragment>(Stack));
		}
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
	for (int32 Number : {22, 23, 24, 25, 26})
	{
		const FString AssetName = FString::Printf(TEXT("BP_ITEM_%03d"), Number);
		const FString ClassPath = FString::Printf(TEXT("/Game/Blueprints/Inventory/%s.%s_C"), *AssetName, *AssetName);
		UClass* ItemClass = LoadClass<AActor>(nullptr, *ClassPath);
		if (!TestNotNull(TEXT("Battle ingredient BP loads"), ItemClass)) return false;
		const UInv_ItemComponent* Component = ItemClass->GetDefaultObject<AActor>()->FindComponentByClass<UInv_ItemComponent>();
		if (!TestNotNull(TEXT("Battle ingredient component exists"), Component)) return false;
		const FInv_ItemManifest& Manifest = Component->GetItemManifest();
		TestEqual(TEXT("Battle ingredients have unique item types"), Manifest.GetItemType().ToString(),
			FString::Printf(TEXT("GameItems.Foods.%03d"), Number));
		const FInv_ItemIdentityFragment* Identity = Manifest.GetFragmentOfType<FInv_ItemIdentityFragment>();
		if (!TestNotNull(TEXT("Battle ingredient has an item ID"), Identity)) return false;
		TestEqual(TEXT("Battle ingredient retains its item ID"), Identity->GetItemId(),
			FName(*FString::Printf(TEXT("item_%03d"), Number)));
	}
	Fixture.Stock->SetLastBattleSucceeded(true);
	Fixture.GameMode->SetMoney(500);
	Fixture.AddItem(TEXT("GameItems.Foods.022"), 4, true, FName(TEXT("item_022")));
	Fixture.AddItem(TEXT("GameItems.Foods.024"), 3, true, FName(TEXT("item_024")));
	Fixture.AddItem(TEXT("GameItems.Foods.023"), 2, true, FName(TEXT("item_023")));
	Fixture.AddItem(TEXT("GameItems.Ingredients.Kimbap"), 5);
	Fixture.AddItem(TEXT("GameItems.Craftables.coin"), 3);
	Fixture.AddItem(TEXT("GameItems.Foods.025"), 5, true, FName(TEXT("item_025")));
	Fixture.AddItem(TEXT("GameItems.Foods.026"), 6, true, FName(TEXT("item_026")));
	Fixture.AddItem(TEXT("GameItems.Ingredients.Vegetable"), 7);
	Fixture.AddItem(TEXT("GameItems.Ingredients.Meat"), 8, true, FName(TEXT("item_999")));
	TestEqual(TEXT("All mapped IDs and unrelated items are present before import"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().Num(), 9);
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Items 022 and 025 become vegetable stock; non-matching item types are ignored"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 9);
	TestEqual(TEXT("Meat stack becomes stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Meat), 3);
	TestEqual(TEXT("Items 023 and 026 become cheese stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Ectoplasm), 8);
	TestEqual(TEXT("Coins add to existing money"), Fixture.GameMode->GetMoney(), 3500);
	TestEqual(TEXT("Converted money persists in game progress"), Fixture.Progress->GetMoney(), 3500);
	TestTrue(TEXT("All carried items including non-ingredients are removed"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().IsEmpty());
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Repeated import cannot add the same stack twice"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 9);
	TestEqual(TEXT("Repeated import cannot pay the same coins twice"), Fixture.GameMode->GetMoney(), 3500);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleStockFailureTest,
	"Metropia.Cooking.BattleReturn.FailureConvertsCarriedItemsAndPreservesExistingStock",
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
	Fixture.GameMode->SetMoney(500);
	Fixture.AddItem(TEXT("GameItems.Craftables.coin"), 2);
	Fixture.AddItem(TEXT("GameItems.Foods.022"), 4, true, FName(TEXT("item_022")));
	Fixture.AddItem(TEXT("GameItems.Foods.024"), 3, true, FName(TEXT("item_024")));
	Fixture.AddItem(TEXT("GameItems.Foods.023"), 2, true, FName(TEXT("item_023")));
	Fixture.AddItem(TEXT("GameItems.Ingredients.Kimbap"), 5);
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestTrue(TEXT("Failure consumes all converted or discarded items"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().IsEmpty());
	TestEqual(TEXT("Failed battle vegetables add to existing stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 11);
	TestEqual(TEXT("Failed battle meat adds to existing stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Meat), 11);
	TestEqual(TEXT("Failed battle ectoplasm adds to existing stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Ectoplasm), 11);
	TestEqual(TEXT("Failed battle coins also become money"), Fixture.GameMode->GetMoney(), 2500);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaStockResetOnProgressResetTest,
	"Metropia.Cooking.BattleReturn.ProgressResetClearsStockAndBattleResult",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaStockResetOnProgressResetTest::RunTest(const FString& Parameters)
{
	MetropiaBattleIngredientStockTests::FScopedSession Fixture(false);
	Fixture.Stock->AddStock(EMeropiaCookingIngredientType::Vegetable, 7);
	Fixture.Stock->AddStock(EMeropiaCookingIngredientType::Meat, 8);
	Fixture.Stock->AddStock(EMeropiaCookingIngredientType::Ectoplasm, 9);
	Fixture.Stock->SetLastBattleSucceeded(true);

	Fixture.Progress->ResetProgress();
	TestEqual(TEXT("New game clears vegetable stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 0);
	TestEqual(TEXT("New game clears meat stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Meat), 0);
	TestEqual(TEXT("New game clears ectoplasm stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Ectoplasm), 0);
	TestFalse(TEXT("New game clears the last battle result"), Fixture.Stock->bLastBattleSucceeded);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleCoinConversionTest,
	"Metropia.Cooking.BattleReturn.CoinConversionRatesStacksAndMoneyLimit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaBattleCoinConversionTest::RunTest(const FString& Parameters)
{
	struct FCase
	{
		int32 Rate;
		int32 FirstStack;
		int32 SecondStack;
		int32 InitialMoney;
		int32 ExpectedMoney;
		bool bStackable = true;
	};
	const FCase Cases[] = {
		{250, 2, 3, 700, 1950},
		{0, 2, 3, 700, 700},
		{-100, 2, 3, 700, 700},
		{1000, 0, -3, 700, 700},
		{1000, 1, 1, 700, 2700, false},
		{1000, 2, 3, MAX_int32 - 500, MAX_int32},
		{MAX_int32, MAX_int32, MAX_int32, 700, MAX_int32}
	};
	for (const FCase& Case : Cases)
	{
		MetropiaBattleIngredientStockTests::FScopedSession Fixture;
		TestEqual(TEXT("Default payout is 1000 per coin"), Fixture.Controller->MoneyPerCoin, 1000);
		Fixture.Controller->MoneyPerCoin = Case.Rate;
		Fixture.GameMode->SetMoney(Case.InitialMoney);
		Fixture.AddItem(TEXT("GameItems.Craftables.coin"), Case.FirstStack, Case.bStackable);
		Fixture.AddItem(TEXT("GameItems.Craftables.coin"), Case.SecondStack, Case.bStackable);
		Fixture.Controller->ImportIngredientStockFromInventory();
		TestEqual(TEXT("Coin payout follows configured rate and money limit"), Fixture.GameMode->GetMoney(), Case.ExpectedMoney);
		TestTrue(TEXT("Converted coins are consumed even with zero payout"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().IsEmpty());
		Fixture.Controller->ImportIngredientStockFromInventory();
		TestEqual(TEXT("Repeated conversion does not pay twice"), Fixture.GameMode->GetMoney(), Case.ExpectedMoney);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleCoinUnavailableTest,
	"Metropia.Cooking.BattleReturn.UnavailableMoneyPreservesItemsUntilRetry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaBattleCoinUnavailableTest::RunTest(const FString& Parameters)
{
	MetropiaBattleIngredientStockTests::FScopedSession Fixture(false);
	Fixture.Progress->SetMoney(500);
	Fixture.AddItem(TEXT("GameItems.Craftables.coin"), 2);
	Fixture.AddItem(TEXT("GameItems.Foods.025"), 3, true, FName(TEXT("item_025")));
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Unavailable money preserves all carried items"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().Num(), 2);
	TestEqual(TEXT("Unavailable money does not add ingredient stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 0);
	TestEqual(TEXT("Unavailable money preserves the balance"), Fixture.Progress->GetMoney(), 500);
	Fixture.CreateGameMode();
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Retry pays preserved coins once"), Fixture.GameMode->GetMoney(), 2500);
	TestEqual(TEXT("Retry converts preserved ingredients once"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 3);
	TestTrue(TEXT("Successful retry consumes items"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().IsEmpty());
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Further retries do not duplicate payment"), Fixture.GameMode->GetMoney(), 2500);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleIngredientTransferTest,
	"Metropia.Cooking.BattleReturn.UniqueBattleItemTypesKeepStacksSeparate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaBattleIngredientTransferTest::RunTest(const FString& Parameters)
{
	MetropiaBattleIngredientStockTests::FScopedSession Fixture(false);
	Fixture.AddItem(TEXT("GameItems.Foods.023"), 2, true, FName(TEXT("item_023")));
	UInv_InventoryComponent* Player = Fixture.Controller->GetPlayerInventoryComponent();
	UInv_InventoryItem* Item23 = Player->GetAllItems().Last();
	AActor* ChestOwner = Fixture.World->SpawnActor<AActor>();
	UInv_InventoryComponent* Chest = NewObject<UInv_InventoryComponent>(ChestOwner);
	ChestOwner->AddInstanceComponent(Chest);
	Chest->RegisterComponent();
	UClass* Item26Class = LoadClass<AActor>(nullptr,
		TEXT("/Game/Blueprints/Inventory/BP_ITEM_026.BP_ITEM_026_C"));
	if (!TestNotNull(TEXT("Item 026 BP loads"), Item26Class)) return false;
	const UInv_ItemComponent* Defaults = Item26Class->GetDefaultObject<AActor>()->FindComponentByClass<UInv_ItemComponent>();
	if (!TestNotNull(TEXT("Item 026 component exists"), Defaults)) return false;

	UInv_InventoryGrid* Grid = NewObject<UInv_InventoryGrid>();
	FindFProperty<FIntProperty>(UInv_InventoryGrid::StaticClass(), TEXT("Columns"))->SetPropertyValue_InContainer(Grid, 1);
	FindFProperty<FIntProperty>(UInv_InventoryGrid::StaticClass(), TEXT("Rows"))->SetPropertyValue_InContainer(Grid, 1);
	auto* Slots = FindFProperty<FArrayProperty>(UInv_InventoryGrid::StaticClass(), TEXT("GridSlots"))
		->ContainerPtrToValuePtr<TArray<TObjectPtr<UInv_GridSlot>>>(Grid);
	UInv_GridSlot* Slot = NewObject<UInv_GridSlot>(Grid);
	Slot->SetIndex(0);
	Slot->SetUpperLeftIndex(0);
	Slot->SetStackCount(2);
	Slot->SetInventoryItem(Item23);
	Slots->Add(Slot);
	TestEqual(TEXT("Item 026 cannot use item 023 stack space in the UI"), Grid->HasRoomForItem(Defaults).TotalRoomToFill, 0);

	for (int32 PickupIndex = 0; PickupIndex < 2; ++PickupIndex)
	{
		AActor* Pickup = Fixture.World->SpawnActor<AActor>();
		UInv_ItemComponent* Component = NewObject<UInv_ItemComponent>(Pickup);
		Pickup->AddInstanceComponent(Component);
		Component->RegisterComponent();
		Component->InitItemManifest(Defaults->GetItemManifest());
		Chest->Server_AddNewItem_Implementation(Component, 2, 0);
		UInv_InventoryItem* Item26 = Chest->GetAllItems().Last();
		Player->Server_TransferItemIntoInventoryStacks_Implementation(Chest, Player, Item26);
		TestTrue(TEXT("The transferred item leaves the chest"), Chest->GetAllItems().IsEmpty());
		TestEqual(TEXT("Different item types occupy separate entries"), Player->GetAllItems().Num(), 2);
		TestEqual(TEXT("Item 023 quantity stays unchanged"), Item23->GetTotalStackCount(), 2);
		UInv_InventoryItem* Received26 = Player->GetAllItems().Last();
		TestEqual(TEXT("Received item retains ID 026"),
			Received26->GetItemManifest().GetFragmentOfType<FInv_ItemIdentityFragment>()->GetItemId(), FName(TEXT("item_026")));
		TestEqual(TEXT("Repeated item 026 pickups merge correctly"), Received26->GetTotalStackCount(), (PickupIndex + 1) * 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleEmptyIngredientMapTest,
	"Metropia.Cooking.BattleReturn.EmptyIngredientMapPreservesItemsUntilConfigured",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaBattleEmptyIngredientMapTest::RunTest(const FString& Parameters)
{
	MetropiaBattleIngredientStockTests::FScopedSession Fixture;
	Fixture.SetIngredientMap({});
	Fixture.GameMode->SetMoney(500);
	Fixture.AddItem(TEXT("GameItems.Craftables.coin"), 2);
	Fixture.AddItem(TEXT("GameItems.Foods.022"), 3, true, FName(TEXT("item_022")));
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Empty ingredient map keeps every carried item"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().Num(), 2);
	TestEqual(TEXT("Empty ingredient map adds no stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 0);
	TestEqual(TEXT("Empty ingredient map does not pay coins"), Fixture.GameMode->GetMoney(), 500);

	Fixture.FillIngredientBlueprints();
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Configuring the map lets the preserved ingredient convert"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 3);
	TestEqual(TEXT("Configuring the map pays the preserved coins once"), Fixture.GameMode->GetMoney(), 2500);
	TestTrue(TEXT("Converted items are consumed"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaBattleIngredientTagMatchTest,
	"Metropia.Cooking.BattleReturn.IngredientMatchesExactItemTypeTagNotItemId",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaBattleIngredientTagMatchTest::RunTest(const FString& Parameters)
{
	MetropiaBattleIngredientStockTests::FScopedSession Fixture;
	// 태그가 BP_ITEM_022의 ItemType과 같으면 ItemId 조각이 없어도 재료로 센다.
	Fixture.AddItem(TEXT("GameItems.Foods.022"), 4);
	// ItemId가 item_022여도 ItemType이 다르면 재료가 아니다.
	Fixture.AddItem(TEXT("GameItems.Ingredients.Vegetable"), 5, true, FName(TEXT("item_022")));
	Fixture.Controller->ImportIngredientStockFromInventory();
	TestEqual(TEXT("Only the exact ItemType tag match becomes vegetable stock"), Fixture.Stock->GetStockCount(EMeropiaCookingIngredientType::Vegetable), 4);
	TestTrue(TEXT("Matched and unmatched items are all removed"), Fixture.Controller->GetPlayerInventoryComponent()->GetAllItems().IsEmpty());
	return true;
}

#endif