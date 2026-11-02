#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/LocalPlayer.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/UI/Cooking/CustomerOrderWidget.h"
#include "Widgets/SWidget.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Cooking/MetropiaTrashCanActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "TimerManager.h"
#include "InputAction.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/Input/MetropiaEnhancedInputComponent.h"
#include "Metropia/AbilitySystem/Ability/MeropiaCookingThrowAbility.h"
#include "Metropia/UI/Cooking/MetropiaCookingPlayerHeldWidget.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/Ability/MetropiaInteractionAbility.h"
#include "Metropia/Actor/Cooking/MetropiaItemSpawner.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "UObject/UnrealType.h"

namespace MetropiaCookingCustomerTableTests
{
	void SetItemType(AMeropiaCookingItemActor* Item, const TCHAR* TagName)
	{
		FInv_ItemManifest& Manifest = Item->GetItemComponent()->GetItemManifestMutable();
		*FindFProperty<FStructProperty>(FInv_ItemManifest::StaticStruct(), TEXT("ItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Manifest) = FGameplayTag::RequestGameplayTag(TagName);
	}
	struct FScopedTable
	{
		FEditorScriptExecutionGuard ScriptExecutionGuard;
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		AMeropiaCookingCustomerTableActor* Table = nullptr;
		AMetropiaCookingCustomerCharacter* Customer = nullptr;
		AActor* Interactor = nullptr;
		UMeropiaCookingHeldItemComponent* HeldItems = nullptr;
		AMeropiaCookingItemActor* FirstItem = nullptr;
		AMeropiaCookingItemActor* SecondItem = nullptr;

		FScopedTable()
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			Table = World->SpawnActor<AMeropiaCookingCustomerTableActor>();
			// 테스트의 시간 진행(0.4초 뒤에도 서빙 중 등)은 1초 딜레이를 전제로 한다. 기본값이 바뀌어도 영향받지 않게 고정한다.
			FindFProperty<FFloatProperty>(Table->GetClass(), TEXT("ServingDelaySeconds"))
				->SetPropertyValue_InContainer(Table, 1.f);
			Customer = World->SpawnActor<AMetropiaCookingCustomerCharacter>();
			Interactor = World->SpawnActor<AActor>();
			HeldItems = NewObject<UMeropiaCookingHeldItemComponent>(Interactor);
			Interactor->AddInstanceComponent(HeldItems);
			HeldItems->RegisterComponent();
			FirstItem = World->SpawnActor<AMeropiaCookingItemActor>();
			SecondItem = World->SpawnActor<AMeropiaCookingItemActor>();
			SetItemType(FirstItem, TEXT("GameItems.Foods.Kimbap"));
			SetItemType(SecondItem, TEXT("GameItems.Foods.MeatKimbap"));
			Customer->SetAssignedTable(Table);
			Customer->SetState(EMetropiaCookingCustomerState::Waiting);
			Table->SetCustomer(Customer);
			Table->OnCustomerReached();
			Advance(0.f);
		}

		~FScopedTable()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		bool Interact() const
		{
			return Table->TryServeHeldFood(Interactor, Customer);
		}

		bool Receive(AActor* Item) const
		{
			return IMeropiaCookingItemReceiverInterface::Execute_TryReceiveItem(Table, Item);
		}

		FTimerHandle GetTimer() const
		{
			return *FindFProperty<FStructProperty>(Table->GetClass(), TEXT("ServingTimerHandle"))
				->ContainerPtrToValuePtr<FTimerHandle>(Table);
		}

		void Advance(float Seconds) const
		{
			// 같은 프레임에서 여러 번 틱해도 타이머가 생략되지 않도록 프레임을 진행한다.
			++GFrameCounter;
			World->GetTimerManager().Tick(Seconds);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerTableDuplicateTest,
	"Metropia.Cooking.CustomerTable.RejectsDuplicateServingAcrossBothPaths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerTableDuplicateTest::RunTest(const FString& Parameters)
{
	// 가격 정보가 없는 네이티브 테스트 아이템에서만 발생하는 경고다.
	AddExpectedMessagePlain(TEXT("RefreshSalePrice BridgeFragment or ExternalItemId is invalid"),
		ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	for (bool bUseInteraction : {true, false})
	{
		MetropiaCookingCustomerTableTests::FScopedTable Fixture;
		if (bUseInteraction)
		{
			TestTrue(TEXT("First food is held"), Fixture.HeldItems->TryPickUp(Fixture.FirstItem));
		}
		TestTrue(TEXT("Second food is held"), Fixture.HeldItems->TryPickUp(Fixture.SecondItem));
		TestTrue(TEXT("First serving starts"), bUseInteraction ? Fixture.Interact() : Fixture.Receive(Fixture.FirstItem));
		const FTimerHandle OriginalTimer = Fixture.GetTimer();
		Fixture.Advance(0.f);
		Fixture.Advance(0.4f);
		const float Remaining = Fixture.World->GetTimerManager().GetTimerRemaining(OriginalTimer);
		TestFalse(TEXT("Repeated interaction is rejected"), Fixture.Interact());
		TestFalse(TEXT("Thrown food is rejected while serving"), Fixture.Receive(Fixture.SecondItem));
		TestFalse(TEXT("Repeated overlap of the same food is rejected"), Fixture.Receive(Fixture.FirstItem));
		TestEqual(TEXT("Rejected food stays in the player's hand"), Fixture.HeldItems->GetHeldItem(), Fixture.SecondItem);
		TestEqual(TEXT("Rejected attempts preserve the original timer"),
			Fixture.World->GetTimerManager().GetTimerRemaining(OriginalTimer), Remaining);
		Fixture.Table->CompleteServing(Fixture.SecondItem);
		TestTrue(TEXT("Unrelated completion leaves the first food intact"), IsValid(Fixture.FirstItem));
		Fixture.Advance(0.7f);
		TestFalse(TEXT("Original timer consumes the first food"), IsValid(Fixture.FirstItem));
		TestTrue(TEXT("Rejected food remains intact"), IsValid(Fixture.SecondItem));
		TestTrue(TEXT("Serving releases the table"), Fixture.Table->IsEmpty());
		TestEqual(TEXT("Customer leaves after serving"), Fixture.Customer->GetState(), EMetropiaCookingCustomerState::Leaving);
		Fixture.Table->CompleteServing(Fixture.FirstItem);
		TestTrue(TEXT("Repeated completion is harmless"), Fixture.Table->IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerTableInvalidInteractionTest,
	"Metropia.Cooking.CustomerTable.RejectionPreservesHeldFood",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerTableInvalidInteractionTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	TestTrue(TEXT("Food is held"), Fixture.HeldItems->TryPickUp(Fixture.FirstItem));
	Fixture.Table->ClearCustomer();
	Fixture.Table->OnCustomerReached();
	TestFalse(TEXT("Stale arrival without a customer rejects interaction"), Fixture.Interact());
	TestEqual(TEXT("Missing customer preserves held food"), Fixture.HeldItems->GetHeldItem(), Fixture.FirstItem);
	Fixture.Table->SetCustomer(Fixture.Customer);
	Fixture.Customer->SetState(EMetropiaCookingCustomerState::MovingToTable);
	TestFalse(TEXT("Moving customer rejects interaction"), Fixture.Interact());
	TestEqual(TEXT("Non-waiting customer preserves held food"), Fixture.HeldItems->GetHeldItem(), Fixture.FirstItem);
	Fixture.Customer->SetState(EMetropiaCookingCustomerState::Waiting);
	*FindFProperty<FStructProperty>(Fixture.Table->GetClass(), TEXT("FoodItemTag"))
		->ContainerPtrToValuePtr<FGameplayTag>(Fixture.Table) = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Foods"));
	MetropiaCookingCustomerTableTests::SetItemType(Fixture.FirstItem, TEXT("GameItems.Ingredients.Raw"));
	TestFalse(TEXT("Non-food item rejects interaction"), Fixture.Interact());
	TestFalse(TEXT("Non-food item rejects receiver path"), Fixture.Receive(Fixture.FirstItem));
	TestEqual(TEXT("Tag rejection preserves held item"), Fixture.HeldItems->GetHeldItem(), Fixture.FirstItem);
	TestFalse(TEXT("Rejected interaction never starts a serving timer"), Fixture.World->GetTimerManager().TimerExists(Fixture.GetTimer()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerTableCancellationTest,
	"Metropia.Cooking.CustomerTable.CancellationRemovesFoodBeforeReuse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerTableCancellationTest::RunTest(const FString& Parameters)
{
	for (bool bClearCustomer : {true, false})
	{
		MetropiaCookingCustomerTableTests::FScopedTable Fixture;
		TestTrue(TEXT("Serving starts"), Fixture.Receive(Fixture.FirstItem));
		const FTimerHandle OriginalTimer = Fixture.GetTimer();
		if (bClearCustomer)
		{
			Fixture.Table->ClearCustomer();
		}
		else
		{
			Fixture.Customer->SetState(EMetropiaCookingCustomerState::Leaving);
			Fixture.Customer->LeaveTable();
		}
		TestFalse(TEXT("Cancellation destroys the food on the table"), IsValid(Fixture.FirstItem));
		TestFalse(TEXT("Cancellation clears the timer"), Fixture.World->GetTimerManager().TimerExists(OriginalTimer));
		Fixture.Customer->SetState(EMetropiaCookingCustomerState::Waiting);
		Fixture.Table->SetCustomer(Fixture.Customer);
		Fixture.Table->OnCustomerReached();
		TestTrue(TEXT("Table accepts new food after cancellation"), Fixture.Receive(Fixture.SecondItem));
		Fixture.Table->CompleteServing(Fixture.FirstItem);
		TestTrue(TEXT("Stale completion preserves the new food"), IsValid(Fixture.SecondItem));
		TestTrue(TEXT("Stale completion preserves the new timer"), Fixture.World->GetTimerManager().TimerExists(Fixture.GetTimer()));
		Fixture.Table->ClearCustomer();
		TestFalse(TEXT("Final cleanup consumes the remaining food"), IsValid(Fixture.SecondItem));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerTableMissingItemTest,
	"Metropia.Cooking.CustomerTable.DestroyedFoodAndZeroDelayReleaseTable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerTableMissingItemTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	FindFProperty<FFloatProperty>(Fixture.Table->GetClass(), TEXT("ServingDelaySeconds"))
		->SetPropertyValue_InContainer(Fixture.Table, 0.f);
	TestTrue(TEXT("Zero delay still starts serving"), Fixture.Receive(Fixture.FirstItem));
	TestFalse(TEXT("Zero delay rejects another food"), Fixture.Receive(Fixture.SecondItem));
	Fixture.FirstItem->Destroy();
	Fixture.Advance(0.f);
	Fixture.Advance(0.01f);
	TestTrue(TEXT("Externally destroyed food still releases the table"), Fixture.Table->IsEmpty());
	TestEqual(TEXT("Destroyed food ends the customer's meal"), Fixture.Customer->GetState(), EMetropiaCookingCustomerState::Leaving);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingFirstHeldFoodTest,
	"Metropia.Cooking.CustomerTable.SelectsFirstFoodAndPreservesOtherItems",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingFirstHeldFoodTest::RunTest(const FString& Parameters)
{
	for (bool bUseCustomer : {true, false})
	{
		MetropiaCookingCustomerTableTests::FScopedTable Fixture;
		// 재료와 완성 음식은 함께 들 수 없으므로 음식도 재료도 아닌 아이템을 쓴다.
		MetropiaCookingCustomerTableTests::SetItemType(Fixture.FirstItem, TEXT("GameItems.Craftables.Rice"));
		AMeropiaCookingItemActor* ThirdItem = Fixture.World->SpawnActor<AMeropiaCookingItemActor>();
		MetropiaCookingCustomerTableTests::SetItemType(ThirdItem, TEXT("GameItems.Foods.VegitableKimbap"));
		TestTrue(TEXT("Non-food item is held first"), Fixture.HeldItems->TryPickUp(Fixture.FirstItem));
		TestTrue(TEXT("First food is held second"), Fixture.HeldItems->TryPickUp(Fixture.SecondItem));
		TestTrue(TEXT("Another food is held third"), Fixture.HeldItems->TryPickUp(ThirdItem));
		TestTrue(TEXT("Customer click and table interaction both find the first food"),
			bUseCustomer ? Fixture.Customer->TryServeHeldFood(Fixture.Interactor) : Fixture.Interact());
		TestEqual(TEXT("Only one item leaves the held array"), Fixture.HeldItems->GetHeldAllItem().Num(), 2);
		TestEqual(TEXT("Ingredient keeps its position"), Fixture.HeldItems->GetHeldItem(0), Fixture.FirstItem);
		TestEqual(TEXT("Later food keeps its order"), Fixture.HeldItems->GetHeldItem(1), ThirdItem);
		TestTrue(TEXT("Selected food stays alive until serving completes"), IsValid(Fixture.SecondItem));
		TestFalse(TEXT("Selected food becomes visible on the table"), Fixture.SecondItem->IsHidden());
		TestTrue(TEXT("Selected food uses the table placement"), Fixture.SecondItem->GetActorLocation().Equals(
			Fixture.Table->GetFoodPlacementTransform().GetLocation()));
		TestFalse(TEXT("Duplicate click cannot serve another food"), Fixture.Customer->TryServeHeldFood(Fixture.Interactor));
		TestEqual(TEXT("Duplicate click preserves the remaining items"), Fixture.HeldItems->GetHeldAllItem().Num(), 2);
		Fixture.Table->ClearCustomer();
		TestFalse(TEXT("Table cleanup consumes only the selected food"), IsValid(Fixture.SecondItem));
		TestTrue(TEXT("Ingredient remains alive"), IsValid(Fixture.FirstItem));
		TestTrue(TEXT("Later food remains alive"), IsValid(ThirdItem));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerHeldFoodRejectionTest,
	"Metropia.Cooking.CustomerTable.RejectsNonFoodAndStaleOrderClicks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerHeldFoodRejectionTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	// 재료와 완성 음식은 함께 들 수 없으므로 음식도 재료도 아닌 아이템을 쓴다.
	MetropiaCookingCustomerTableTests::SetItemType(Fixture.FirstItem, TEXT("GameItems.Craftables.Rice"));
	TestTrue(TEXT("Non-food item is held"), Fixture.HeldItems->TryPickUp(Fixture.FirstItem));
	TestFalse(TEXT("Empty configured food tag still rejects ingredients"), Fixture.Table->TryAcceptFoodItem(Fixture.FirstItem));
	TestFalse(TEXT("Click with only ingredients is rejected"), Fixture.Customer->TryServeHeldFood(Fixture.Interactor));
	TestFalse(TEXT("Click without an interactor is rejected"), Fixture.Customer->TryServeHeldFood(nullptr));
	TestEqual(TEXT("Rejected click preserves ingredients"), Fixture.HeldItems->GetHeldItem(), Fixture.FirstItem);
	TestTrue(TEXT("Food is added"), Fixture.HeldItems->TryPickUp(Fixture.SecondItem));
	Fixture.Customer->SetState(EMetropiaCookingCustomerState::Leaving);
	TestFalse(TEXT("Leaving customer rejects clicks"), Fixture.Customer->TryServeHeldFood(Fixture.Interactor));
	Fixture.Customer->SetState(EMetropiaCookingCustomerState::Waiting);
	AMetropiaCookingCustomerCharacter* OtherCustomer = Fixture.World->SpawnActor<AMetropiaCookingCustomerCharacter>();
	OtherCustomer->SetState(EMetropiaCookingCustomerState::Waiting);
	Fixture.Table->SetCustomer(OtherCustomer);
	TestFalse(TEXT("Old order cannot serve a replacement customer"), Fixture.Customer->TryServeHeldFood(Fixture.Interactor));
	Fixture.Table->SetCustomer(Fixture.Customer);
	Fixture.Customer->SetAssignedTable(nullptr);
	TestFalse(TEXT("Unassigned customer rejects clicks"), Fixture.Customer->TryServeHeldFood(Fixture.Interactor));
	TestEqual(TEXT("All failed attempts preserve both items"), Fixture.HeldItems->GetHeldAllItem().Num(), 2);
	TestFalse(TEXT("Failed attempts never create a timer"), Fixture.World->GetTimerManager().TimerExists(Fixture.GetTimer()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingHeldItemReleaseTest,
	"Metropia.Cooking.CustomerTable.ReleaseRequiresOwnershipAndPreservesActor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingHeldItemReleaseTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	TestTrue(TEXT("First item is held"), Fixture.HeldItems->TryPickUp(Fixture.FirstItem));
	TestFalse(TEXT("Unheld item cannot be released"), Fixture.HeldItems->TryReleaseItem(Fixture.SecondItem));
	TestTrue(TEXT("Unheld item is never destroyed"), IsValid(Fixture.SecondItem));
	TestTrue(TEXT("Second item is held"), Fixture.HeldItems->TryPickUp(Fixture.SecondItem));
	TestTrue(TEXT("Selected second item is released"), Fixture.HeldItems->TryReleaseItem(Fixture.SecondItem));
	TestTrue(TEXT("Released item remains alive"), IsValid(Fixture.SecondItem));
	TestEqual(TEXT("Other item remains held"), Fixture.HeldItems->GetHeldItem(), Fixture.FirstItem);
	TestFalse(TEXT("Same item cannot be released twice"), Fixture.HeldItems->TryReleaseItem(Fixture.SecondItem));
	TestFalse(TEXT("Null release is rejected"), Fixture.HeldItems->TryReleaseItem(nullptr));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerReceiverTest,
	"Metropia.Cooking.CustomerTable.CustomerReceiverDelegatesToAssignedTable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerReceiverTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	MetropiaCookingCustomerTableTests::SetItemType(Fixture.FirstItem, TEXT("GameItems.Ingredients.Raw"));
	auto Receive = [&](AActor* Item)
	{
		return IMeropiaCookingItemReceiverInterface::Execute_TryReceiveItem(Fixture.Customer, Item);
	};
	TestFalse(TEXT("Customer rejects null items"), Receive(nullptr));
	TestFalse(TEXT("Customer rejects ingredients"), Receive(Fixture.FirstItem));
	Fixture.Customer->SetState(EMetropiaCookingCustomerState::MovingToTable);
	TestFalse(TEXT("Moving customer rejects food"), Receive(Fixture.SecondItem));
	Fixture.Customer->SetState(EMetropiaCookingCustomerState::Waiting);
	Fixture.Table->ClearCustomer();
	TestFalse(TEXT("Stale table assignment rejects food"), Receive(Fixture.SecondItem));
	Fixture.Table->SetCustomer(Fixture.Customer);
	Fixture.Table->OnCustomerReached();
	TestTrue(TEXT("Valid customer forwards food to its table"), Receive(Fixture.SecondItem));
	TestTrue(TEXT("Forwarded food starts the existing serving timer"), Fixture.World->GetTimerManager().TimerExists(Fixture.GetTimer()));
	TestFalse(TEXT("Repeated receiver call is rejected"), Receive(Fixture.SecondItem));
	Fixture.Table->ClearCustomer();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerOrderWidgetClickTest,
	"Metropia.Cooking.CustomerTable.OrderWidgetClickUsesOwningPlayersHeldFood",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerOrderWidgetClickTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	AMeropiaCookingPlayerController* Controller = Fixture.World->SpawnActor<AMeropiaCookingPlayerController>();
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	LocalPlayer->PlayerController = Controller;
	Controller->Player = LocalPlayer;
	Fixture.World->AddController(Controller);
	AMeropiaCookingLevelCharacter* Player = Fixture.World->SpawnActor<AMeropiaCookingLevelCharacter>();
	Controller->Possess(Player);
	UClass* WidgetClass = LoadClass<UCustomerOrderWidget>(nullptr,
		TEXT("/Game/Blueprints/UI/Cooking/WBP_OrderIcon.WBP_OrderIcon_C"));
	if (!TestNotNull(TEXT("Order icon derives from CustomerOrderWidget"), WidgetClass))
	{
		return false;
	}
	TArray<UWidgetComponent*> WidgetComponents;
	Fixture.Customer->GetComponents(WidgetComponents);
	UWidgetComponent* OrderComponent = nullptr;
	for (UWidgetComponent* Component : WidgetComponents)
	{
		if (Component->GetFName() == TEXT("OrderIconWidget"))
		{
			OrderComponent = Component;
			break;
		}
	}
	if (!TestNotNull(TEXT("Customer has an order component"), OrderComponent))
	{
		return false;
	}
	OrderComponent->SetWidgetClass(WidgetClass);
	Fixture.Customer->DispatchBeginPlay();
	UCustomerOrderWidget* Widget = Cast<UCustomerOrderWidget>(OrderComponent->GetUserWidgetObject());
	if (!TestNotNull(TEXT("Customer creates its order widget"), Widget))
	{
		return false;
	}
	TestEqual(TEXT("BeginPlay binds the widget to its customer"), Widget->GetCustomer(), Fixture.Customer);
	TestEqual(TEXT("Widget resolves its owning controller"), Widget->GetOwningPlayer(), static_cast<APlayerController*>(Controller));
	TestEqual(TEXT("Order icon accepts hit tests"), Widget->GetVisibility(), ESlateVisibility::Visible);
	// 재료와 완성 음식은 함께 들 수 없으므로 음식도 재료도 아닌 아이템을 쓴다.
	MetropiaCookingCustomerTableTests::SetItemType(Fixture.FirstItem, TEXT("GameItems.Craftables.Rice"));
	UMeropiaCookingHeldItemComponent* HeldItems = Player->GetHeldItemComponent();
	TestTrue(TEXT("Player holds non-food item first"), HeldItems->TryPickUp(Fixture.FirstItem));
	TestTrue(TEXT("Player holds food second"), HeldItems->TryPickUp(Fixture.SecondItem));
	const TSharedRef<SWidget> SlateWidget = Widget->TakeWidget();
	const TSet<FKey> RightButtons{EKeys::RightMouseButton};
	const FPointerEvent RightClick(0, FVector2D::ZeroVector, FVector2D::ZeroVector, RightButtons,
		EKeys::RightMouseButton, 0.f, FModifierKeysState());
	SlateWidget->OnMouseButtonDown(FGeometry(), RightClick);
	TestEqual(TEXT("Right click does not serve food"), HeldItems->GetHeldAllItem().Num(), 2);
	const TSet<FKey> LeftButtons{EKeys::LeftMouseButton};
	const FPointerEvent LeftClick(0, FVector2D::ZeroVector, FVector2D::ZeroVector, LeftButtons,
		EKeys::LeftMouseButton, 0.f, FModifierKeysState());
	TestTrue(TEXT("Left click is handled by the widget"), SlateWidget->OnMouseButtonDown(FGeometry(), LeftClick).IsEventHandled());
	TestEqual(TEXT("Click releases the owning player's first food"), HeldItems->GetHeldAllItem().Num(), 1);
	TestEqual(TEXT("Click preserves the owning player's ingredient"), HeldItems->GetHeldItem(), Fixture.FirstItem);
	TestTrue(TEXT("Click starts the table's serving timer"), Fixture.World->GetTimerManager().TimerExists(Fixture.GetTimer()));
	SlateWidget->OnMouseButtonDoubleClick(FGeometry(), LeftClick);
	TestEqual(TEXT("Double click cannot consume another item"), HeldItems->GetHeldAllItem().Num(), 1);
	Widget->SetCustomer(nullptr);
	TestFalse(TEXT("Unbound widget cannot submit a serving request"), Widget->TryServeOrder());
	Fixture.Table->ClearCustomer();
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingAcquireSafetyTest,
	"Metropia.Cooking.InteractionFlow.AcquisitionCannotAutoServeHeldFood",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingAcquireSafetyTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	TestTrue(TEXT("Spawner acquisition succeeds"), Fixture.HeldItems->TryAcquireItem(AMeropiaCookingItemActor::StaticClass()));
	AMeropiaCookingItemActor* Food = Fixture.HeldItems->GetHeldItem();
	if (!TestNotNull(TEXT("Acquired item exists"), Food)) return false;
	MetropiaCookingCustomerTableTests::SetItemType(Food, TEXT("GameItems.Foods.Kimbap"));
	TestFalse(TEXT("Acquired food cannot auto receive"), Food->CanAutoReceive());
	TestFalse(TEXT("Acquired actor collision is disabled"), Food->GetActorEnableCollision());
	TestEqual(TEXT("Acquired mesh has no collision"), Food->GetItemMesh()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestTrue(TEXT("Acquired food is hidden"), Food->IsHidden());
	TestFalse(TEXT("Receiver rejects held food"), Fixture.Receive(Food));
	TestEqual(TEXT("Rejected overlap leaves food in inventory"), Fixture.HeldItems->GetHeldItem(), Food);
	TestFalse(TEXT("Acquisition never starts serving"), Fixture.World->GetTimerManager().TimerExists(Fixture.GetTimer()));
	TestEqual(TEXT("Customer stays waiting"), Fixture.Customer->GetState(), EMetropiaCookingCustomerState::Waiting);
	TestTrue(TEXT("Explicit order click still serves held food"), Fixture.Customer->TryServeHeldFood(Fixture.Interactor));
	TestFalse(TEXT("Serving releases the inventory"), Fixture.HeldItems->IsHolding());
	TestTrue(TEXT("Explicit serving starts its timer"), Fixture.World->GetTimerManager().TimerExists(Fixture.GetTimer()));
	Fixture.Table->ClearCustomer();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingHeldDestructionTest,
	"Metropia.Cooking.InteractionFlow.DestroyedItemsReleaseCapacityAndPreserveOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingHeldDestructionTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	AMeropiaCookingItemActor* Third = Fixture.World->SpawnActor<AMeropiaCookingItemActor>();
	TestTrue(TEXT("First pickup succeeds"), Fixture.HeldItems->TryPickUp(Fixture.FirstItem));
	TestFalse(TEXT("Duplicate pickup is rejected"), Fixture.HeldItems->TryPickUp(Fixture.FirstItem));
	TestFalse(TEXT("Unowned food cannot be discarded"), Fixture.HeldItems->TryDiscardItem(Fixture.SecondItem));
	TestTrue(TEXT("Second pickup succeeds"), Fixture.HeldItems->TryPickUp(Fixture.SecondItem));
	TestTrue(TEXT("Third pickup succeeds"), Fixture.HeldItems->TryPickUp(Third));
	TestTrue(TEXT("Three items fill inventory"), Fixture.HeldItems->IsFull());
	Fixture.FirstItem->Destroy();
	TestFalse(TEXT("External destruction releases capacity"), Fixture.HeldItems->IsFull());
	TestEqual(TEXT("Destroyed slot is removed immediately"), Fixture.HeldItems->GetHeldAllItem().Num(), 2);
	TestEqual(TEXT("Remaining first item keeps order"), Fixture.HeldItems->GetHeldItem(), Fixture.SecondItem);
	TestEqual(TEXT("Remaining second item keeps order"), Fixture.HeldItems->GetHeldItem(1), Third);
	TestFalse(TEXT("Invalid throw preserves inventory"), Fixture.HeldItems->TryThrow(FVector::ZeroVector, FVector::ZeroVector, 100.f));
	Fixture.HeldItems->ClearHeldItems();
	TestFalse(TEXT("Consumed inventory is empty"), Fixture.HeldItems->IsHolding());
	TestFalse(TEXT("Consumed actors do not leak"), IsValid(Third) || IsValid(Fixture.SecondItem));
	TestTrue(TEXT("Acquisition works after cleanup"), Fixture.HeldItems->TryAcquireItem(AMeropiaCookingItemActor::StaticClass()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingInteractionTargetTest,
	"Metropia.Cooking.InteractionFlow.RejectedFocusDoesNotInteractWithAnotherSpawner",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingInteractionTargetTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	AMeropiaCookingLevelCharacter* Player = Fixture.World->SpawnActor<AMeropiaCookingLevelCharacter>();
	AMetropiaItemSpawner* Near = Fixture.World->SpawnActor<AMetropiaItemSpawner>();
	AMetropiaItemSpawner* Far = Fixture.World->SpawnActor<AMetropiaItemSpawner>();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Near->GetSpawnerMesh()->SetStaticMesh(Cube);
	Far->GetSpawnerMesh()->SetStaticMesh(Cube);
	Near->SetActorLocation(FVector(100.f, 0.f, 0.f));
	Far->SetActorLocation(FVector(250.f, 0.f, 0.f));
	Far->ItemActorClass = AMeropiaCookingItemActor::StaticClass();
	TestEqual(TEXT("Closest visible focus is selected"), Player->FindClosestWorldInteractable(), static_cast<AActor*>(Near));
	UMetropiaAbilitySystemComponent* ASC = Cast<UMetropiaAbilitySystemComponent>(Player->GetAbilitySystemComponent());
	ASC->InitAbilityActorInfo(Player, Player);
	const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(FGameplayAbilitySpec(UMetropiaInteractionAbility::StaticClass()));
	ASC->TryActivateAbility(Handle);
	TestFalse(TEXT("Rejected nearest spawner does not acquire from farther spawner"), Player->GetHeldItemComponent()->IsHolding());
	TestFalse(TEXT("Rejected interaction releases its state tag"), ASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Interaction));
	Near->ItemActorClass = AMeropiaCookingItemActor::StaticClass();
	ASC->TryActivateAbility(Handle);
	TestEqual(TEXT("Successful interaction acquires exactly one item"), Player->GetHeldItemComponent()->GetHeldAllItem().Num(), 1);
	TestFalse(TEXT("Successful interaction releases its state tag"), ASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Interaction));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingThrowInputTest,
	"Metropia.Cooking.InteractionFlow.ThrowPressDoesNotRepeatWhileHeld",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingThrowInputTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	AMeropiaCookingPlayerController* Controller = Fixture.World->SpawnActor<AMeropiaCookingPlayerController>();
	AMeropiaCookingLevelCharacter* Player = Fixture.World->SpawnActor<AMeropiaCookingLevelCharacter>();
	Controller->Possess(Player);
	UMetropiaAbilitySystemComponent* ASC = Cast<UMetropiaAbilitySystemComponent>(Player->GetAbilitySystemComponent());
	ASC->InitAbilityActorInfo(Player, Player);
	const FGameplayTag ThrowTag = FMetropiaGameplayTags::Get().InputTag_Cooking_Throw;
	FGameplayAbilitySpec Spec(UMeropiaCookingThrowAbility::StaticClass());
	Spec.DynamicAbilityTags.AddTag(ThrowTag);
	ASC->GiveAbility(Spec);
	UMetropiaInputConfig* Config = NewObject<UMetropiaInputConfig>(Controller);
	UInputAction* Action = NewObject<UInputAction>(Config);
	FMetropiaInputAction Entry;
	Entry.InputAction = Action;
	Entry.InputTag = ThrowTag;
	Config->InputActions.Add(Entry);
	FindFProperty<FObjectPropertyBase>(Controller->GetClass(), TEXT("CookingInputConfig"))->SetObjectPropertyValue_InContainer(Controller, Config);
	UMetropiaEnhancedInputComponent* Input = NewObject<UMetropiaEnhancedInputComponent>(Controller);
	Controller->InputComponent = Input;
	Input->RegisterComponent();
	Controller->InitInputSystem();
	UMeropiaCookingHeldItemComponent* Held = Player->GetHeldItemComponent();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	// G키 버리기는 캐릭터가 참조한 쓰레기통의 Billboard 위치에 드랍한 뒤 제거한다.
	AMetropiaTrashCanActor* TrashCan = Fixture.World->SpawnActor<AMetropiaTrashCanActor>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator);
	TrashCan->DiscardDestroyDelay = 0.f;
	Player->SetTrashCanActor(TrashCan);
	AMeropiaCookingItemActor* FirstItem = nullptr;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		AMeropiaCookingItemActor* Item = Fixture.World->SpawnActor<AMeropiaCookingItemActor>();
		Item->GetItemMesh()->SetStaticMesh(Cube);
		Held->TryPickUp(Item);
		if (!FirstItem) FirstItem = Item;
	}
	const FVector DropLocation = TrashCan->GetDropLocation();
	// 실제 컨트롤러에 바인딩된 누름, 유지, 해제 이벤트를 순서대로 실행한다.
	auto Execute = [&](ETriggerEvent Event)
	{
		for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Input->GetActionEventBindings())
		{
			if (Binding->GetAction() == Action && Binding->GetTriggerEvent() == Event)
			{
				Binding->Execute(FInputActionInstance(Action));
			}
		}
	};
	Execute(ETriggerEvent::Started);
	TestEqual(TEXT("Press discards one item"), Held->GetHeldAllItem().Num(), 2);
	TestTrue(TEXT("Discarded item is removed from the world"), !IsValid(FirstItem));
	TestTrue(TEXT("Drop location follows the trash can billboard"), DropLocation.Equals(TrashCan->GetDropLocation()) && DropLocation.X > 400.f);
	for (int32 Frame = 0; Frame < 5; ++Frame) Execute(ETriggerEvent::Triggered);
	TestEqual(TEXT("Held frames preserve remaining food"), Held->GetHeldAllItem().Num(), 2);
	Execute(ETriggerEvent::Completed);
	Execute(ETriggerEvent::Started);
	TestEqual(TEXT("Next press discards the next item"), Held->GetHeldAllItem().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingHeldUIRecoveryTest,
	"Metropia.Cooking.InteractionFlow.HeldUIRecoversAfterMissingIconAndDestruction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingHeldUIRecoveryTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	AMeropiaCookingPlayerController* Controller = Fixture.World->SpawnActor<AMeropiaCookingPlayerController>();
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	LocalPlayer->PlayerController = Controller;
	Controller->Player = LocalPlayer;
	Fixture.World->AddController(Controller);
	AMeropiaCookingLevelCharacter* Player = Fixture.World->SpawnActor<AMeropiaCookingLevelCharacter>();
	Controller->Possess(Player);
	UMetropiaCookingPlayerHeldWidget* Widget = CreateWidget<UMetropiaCookingPlayerHeldWidget>(Controller);
	Widget->ItemIcon1 = NewObject<UWorldIconWidget>(Widget);
	Widget->ItemIcon2 = NewObject<UWorldIconWidget>(Widget);
	Widget->ItemIcon3 = NewObject<UWorldIconWidget>(Widget);
	UWidgetComponent* Component = nullptr;
	TArray<UWidgetComponent*> Components;
	Player->GetComponents(Components);
	for (UWidgetComponent* Candidate : Components)
	{
		if (Candidate->GetFName() == TEXT("HeldItemIconWidget")) Component = Candidate;
	}
	if (!TestNotNull(TEXT("Held widget component exists"), Component)) return false;
	Component->SetWidget(Widget);
	UMeropiaCookingHeldItemComponent* Held = Player->GetHeldItemComponent();
	FScriptDelegate Refresh;
	Refresh.BindUFunction(Player, TEXT("RefreshHeldItemIcon"));
	Held->OnHeldItemChangedNative.AddUnique(Refresh);
	FInv_ItemManifest& Manifest = Fixture.SecondItem->GetItemComponent()->GetItemManifestMutable();
	Manifest.GetFragmentsMutable().Add(TInstancedStruct<FInv_ItemFragment>::Make<FInv_ImageFragment>());
	FInv_ImageFragment* Image = Manifest.GetFragmentOfTypeMutable<FInv_ImageFragment>();
	UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	if (!TestNotNull(TEXT("Test icon exists"), Texture)) return false;
	FindFProperty<FObjectPropertyBase>(FInv_ImageFragment::StaticStruct(), TEXT("Icon"))->SetObjectPropertyValue_InContainer(Image, Texture);
	AddExpectedMessagePlain(TEXT("RefreshHeldItemIcon found no icon fragment"), ELogVerbosity::Warning,
		EAutomationExpectedMessageFlags::Contains, 2);
	Held->TryPickUp(Fixture.FirstItem);
	Held->TryPickUp(Fixture.SecondItem);
	TestTrue(TEXT("One missing icon does not hide the whole widget"), Component->IsVisible());
	TestEqual(TEXT("Missing icon slot is cleared"), Widget->ItemIcon1->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("Later valid icon is shown"), Widget->ItemIcon2->GetVisibility(), ESlateVisibility::Visible);
	Fixture.FirstItem->Destroy();
	TestEqual(TEXT("Remaining icon follows inventory order"), Widget->ItemIcon1->GetVisibility(), ESlateVisibility::Visible);
	TestEqual(TEXT("Old slot is cleared after destruction"), Widget->ItemIcon2->GetVisibility(), ESlateVisibility::Collapsed);
	Fixture.SecondItem->Destroy();
	TestFalse(TEXT("Empty inventory hides its world widget"), Component->IsVisible());
	TestEqual(TEXT("Empty inventory clears its icons"), Widget->ItemIcon1->GetVisibility(), ESlateVisibility::Collapsed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingSameIngredientPickupTest,
	"Metropia.Cooking.InteractionFlow.SameIngredientCannotBePickedTwice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingSameIngredientPickupTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	auto SpawnItem = [&Fixture](const TCHAR* Tag)
	{
		AMeropiaCookingItemActor* Item = Fixture.World->SpawnActor<AMeropiaCookingItemActor>();
		MetropiaCookingCustomerTableTests::SetItemType(Item, Tag);
		return Item;
	};
	UMeropiaCookingHeldItemComponent* Held = Fixture.HeldItems;
	AMeropiaCookingItemActor* Vegetable = SpawnItem(TEXT("GameItems.Ingredients.Vegetable"));
	AMeropiaCookingItemActor* SecondVegetable = SpawnItem(TEXT("GameItems.Ingredients.Vegetable"));
	AMeropiaCookingItemActor* Meat = SpawnItem(TEXT("GameItems.Ingredients.Meat"));

	TestTrue(TEXT("First vegetable is picked"), Held->TryPickUp(Vegetable));
	TestTrue(TEXT("Holding the type is detected"),
		Held->IsHoldingSameIngredient(FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ingredients.Vegetable"))));
	TestFalse(TEXT("Second vegetable is rejected"), Held->TryPickUp(SecondVegetable));
	TestTrue(TEXT("Rejected vegetable stays in the world"), IsValid(SecondVegetable) && !SecondVegetable->GetHoldingComponent());
	TestEqual(TEXT("Rejection keeps the held count"), Held->GetHeldAllItem().Num(), 1);
	TestTrue(TEXT("A different ingredient is still picked"), Held->TryPickUp(Meat));
	TestEqual(TEXT("Different ingredients are held together"), Held->GetHeldAllItem().Num(), 2);

	TestTrue(TEXT("Discarding releases the type"), Held->TryDiscardItem(Vegetable));
	TestTrue(TEXT("Same ingredient can be picked after release"), Held->TryPickUp(SecondVegetable));

	// 완성 음식은 같은 종류여도 제한하지 않는다.
	Held->ClearHeldItems();
	TestTrue(TEXT("First food is picked"), Held->TryPickUp(SpawnItem(TEXT("GameItems.Foods.Kimbap"))));
	TestTrue(TEXT("Same food type is not limited"), Held->TryPickUp(SpawnItem(TEXT("GameItems.Foods.Kimbap"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingFoodIngredientExclusionTest,
	"Metropia.Cooking.InteractionFlow.FoodAndIngredientCannotBeHeldTogether",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingFoodIngredientExclusionTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerTableTests::FScopedTable Fixture;
	auto SpawnItem = [&Fixture](const TCHAR* Tag)
	{
		AMeropiaCookingItemActor* Item = Fixture.World->SpawnActor<AMeropiaCookingItemActor>();
		MetropiaCookingCustomerTableTests::SetItemType(Item, Tag);
		return Item;
	};
	UMeropiaCookingHeldItemComponent* Held = Fixture.HeldItems;
	const FGameplayTag VegetableTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ingredients.Vegetable"));
	const FGameplayTag FoodTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Foods.Kimbap"));
	const FGameplayTag RiceTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Craftables.Rice"));

	// 완성 음식을 들면 재료를 못 집는다.
	AMeropiaCookingItemActor* Food = SpawnItem(TEXT("GameItems.Foods.Kimbap"));
	AMeropiaCookingItemActor* Vegetable = SpawnItem(TEXT("GameItems.Ingredients.Vegetable"));
	TestTrue(TEXT("Food is picked first"), Held->TryPickUp(Food));
	TestFalse(TEXT("Ingredient cannot be held with food"), Held->CanHoldTogetherWithItemType(VegetableTag));
	TestFalse(TEXT("Ingredient actor cannot be held with food"), Held->CanHoldTogetherWithItem(Vegetable));
	TestFalse(TEXT("Ingredient pickup is rejected while holding food"), Held->TryPickUp(Vegetable));
	TestTrue(TEXT("Rejected ingredient stays in the world"), IsValid(Vegetable) && !Vegetable->GetHoldingComponent());
	TestEqual(TEXT("Rejection keeps the held count"), Held->GetHeldAllItem().Num(), 1);
	TestTrue(TEXT("Another food can still be held"), Held->CanHoldTogetherWithItemType(FoodTag));
	TestTrue(TEXT("Items that are neither food nor ingredient are not limited"), Held->CanHoldTogetherWithItemType(RiceTag));

	// 재료를 들면 완성 음식을 못 집는다.
	Held->ClearHeldItems();
	AMeropiaCookingItemActor* SecondVegetable = SpawnItem(TEXT("GameItems.Ingredients.Vegetable"));
	AMeropiaCookingItemActor* SecondFood = SpawnItem(TEXT("GameItems.Foods.Kimbap"));
	TestTrue(TEXT("Ingredient is picked first"), Held->TryPickUp(SecondVegetable));
	TestFalse(TEXT("Food cannot be held with an ingredient"), Held->CanHoldTogetherWithItemType(FoodTag));
	TestFalse(TEXT("Food pickup is rejected while holding an ingredient"), Held->TryPickUp(SecondFood));
	TestEqual(TEXT("Rejection keeps the held count"), Held->GetHeldAllItem().Num(), 1);

	// 손을 비우면 다시 집을 수 있다.
	TestTrue(TEXT("Discarding the ingredient frees the hand"), Held->TryDiscardItem(SecondVegetable));
	TestTrue(TEXT("Food can be picked after the hand is empty"), Held->TryPickUp(SecondFood));
	return true;
}

#endif
