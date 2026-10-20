#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "TimerManager.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCuttingBoardActor.h"
#include "Metropia/Actor/Cooking/MetropiaTrashCanActor.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingFocusHighlightTest,
	"Metropia.Cooking.Highlight.BoardAndTrashCan",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingFocusHighlightTest::RunTest(const FString& Parameters)
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	AMeropiaCookingCuttingBoardActor* Board = World->SpawnActor<AMeropiaCookingCuttingBoardActor>();
	AMetropiaTrashCanActor* Trash = World->SpawnActor<AMetropiaTrashCanActor>();
	TestTrue(TEXT("bIgnoreFocus defaults to true"), Trash->bIgnoreFocus);
	Trash->bIgnoreFocus = false; // 아래 포커스 기반 검증은 포커스 모드로 진행한다.
	APawn* Pawn = World->SpawnActor<APawn>();
	USphereComponent* Sphere = NewObject<USphereComponent>(Pawn);
	Pawn->SetRootComponent(Sphere);
	Pawn->AddInstanceComponent(Sphere);
	Sphere->RegisterComponent();
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	LocalPlayer->PlayerController = Controller;
	Controller->Player = LocalPlayer;
	World->AddController(Controller);
	Controller->Possess(Pawn);
	UMeropiaCookingHeldItemComponent* Held = NewObject<UMeropiaCookingHeldItemComponent>(Pawn);
	Pawn->AddInstanceComponent(Held);
	Held->RegisterComponent();

	auto SetTag = [Board](const TCHAR* Name, const TCHAR* Tag)
	{
		*FindFProperty<FStructProperty>(Board->GetClass(), Name)->ContainerPtrToValuePtr<FGameplayTag>(Board)
			= FGameplayTag::RequestGameplayTag(Tag);
	};
	SetTag(TEXT("KimbapIngredientTag"), TEXT("GameItems.Ingredients.Kimbap"));
	SetTag(TEXT("VegetableIngredientTag"), TEXT("GameItems.Ingredients.Vegetable"));
	SetTag(TEXT("MeatIngredientTag"), TEXT("GameItems.Ingredients.Meat"));
	SetTag(TEXT("EctoplasmIngredientTag"), TEXT("GameItems.Ingredients.Ectoplasm"));
	for (const TCHAR* Name : { TEXT("NormalKimbap"), TEXT("VegitableKimbap"), TEXT("MeatKimbap"),
		TEXT("VegitableMeatKimbap"), TEXT("EctoplasmKimbap"), TEXT("MeatEctoplasmKimbap") })
	{
		FindFProperty<FClassProperty>(Board->GetClass(), Name)->SetObjectPropertyValue_InContainer(
			Board, AMeropiaCookingItemActor::StaticClass());
	}
	UMaterialInterface* Overlay = UMaterial::GetDefaultMaterial(MD_Surface);
	FindFProperty<FObjectProperty>(Board->GetClass(), TEXT("FocusOverlayMaterial"))
		->SetObjectPropertyValue_InContainer(Board, Overlay);
	Trash->FocusOverlayMaterial = Overlay;

	auto AddIngredient = [World, Held](const TCHAR* Tag)
	{
		AMeropiaCookingItemActor* Item = World->SpawnActor<AMeropiaCookingItemActor>();
		FInv_ItemManifest& Manifest = Item->GetItemComponent()->GetItemManifestMutable();
		*FindFProperty<FStructProperty>(FInv_ItemManifest::StaticStruct(), TEXT("ItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Manifest) = FGameplayTag::RequestGameplayTag(Tag);
		Held->TryPickUp(Item);
		return Item;
	};

	// BP에서 뚜껑 같은 메시를 추가한 상황을 흉내 낸다. 실제 BP_TrashCanActor는 MainMesh 외에 SM_TrashCanLid 메시가 하나 더 있다.
	// 에디터 데이터처럼 ItemTrace를 무시하도록 만들어 두고, BeginPlay가 이를 Block으로 바로잡는지 본다.
	UStaticMeshComponent* TrashMesh = Trash->FindComponentByClass<UStaticMeshComponent>();
	UStaticMeshComponent* TrashLid = NewObject<UStaticMeshComponent>(Trash);
	Trash->AddInstanceComponent(TrashLid);
	TrashLid->RegisterComponent();
	TrashMesh->SetCollisionResponseToChannel(ECC_ItemTrace, ECR_Ignore);
	TrashLid->SetCollisionResponseToChannel(ECC_ItemTrace, ECR_Ignore);

	World->InitializeActorsForPlay(FURL());
	World->GetWorldSettings()->NotifyBeginPlay();

	TArray<UStaticMeshComponent*> BoardMeshes;
	Board->GetComponents(BoardMeshes);
	if (!TestEqual(TEXT("Board has table and cutting board meshes"), BoardMeshes.Num(), 2)
		|| !TestNotNull(TEXT("Trash can mesh exists"), TrashMesh))
	{
		World->EndPlay(EEndPlayReason::Quit);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		return false;
	}

	// 포커스 탐색(ECC_ItemTrace)이 이 액터들을 찾을 수 있어야 하이라이트가 켜진다. 스포너와 같이 Block이어야 한다.
	for (const UStaticMeshComponent* Mesh : BoardMeshes)
	{
		TestEqual(TEXT("Board mesh blocks the interaction trace"), Mesh->GetCollisionResponseToChannel(ECC_ItemTrace), ECR_Block);
		TestTrue(TEXT("Board mesh opts out of Nanite so the translucent overlay can render"), Mesh->IsDisallowNanite());
	}
	TestEqual(TEXT("Trash can body blocks the interaction trace"), TrashMesh->GetCollisionResponseToChannel(ECC_ItemTrace), ECR_Block);
	TestEqual(TEXT("Trash can lid blocks the interaction trace"), TrashLid->GetCollisionResponseToChannel(ECC_ItemTrace), ECR_Block);

	auto ExpectBoardOverlay = [this, &BoardMeshes](const UMaterialInterface* Expected, const TCHAR* What)
	{
		for (const UStaticMeshComponent* Mesh : BoardMeshes)
		{
			TestTrue(What, Mesh->GetOverlayMaterial() == Expected);
		}
	};

	// 도마는 포커스 중이면서 그 플레이어가 조합 가능(CanCook)할 때만 하이라이트한다.
	ExpectBoardOverlay(nullptr, TEXT("Board starts without overlay"));
	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(Board, Pawn, true);
	ExpectBoardOverlay(nullptr, TEXT("Focused board with empty hands is not highlighted"));
	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(Board, Pawn, false);

	// 쓰레기통은 포커스 중이면서 아이템을 1개 이상 들고 있을 때만 하이라이트한다.
	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(Trash, Pawn, true);
	TestNull(TEXT("Focused trash can with empty hands is not highlighted"), TrashMesh->GetOverlayMaterial());
	AddIngredient(TEXT("GameItems.Ingredients.Kimbap"));
	TestEqual(TEXT("Picking up an item highlights the focused trash can"), TrashMesh->GetOverlayMaterial(), Overlay);
	TestEqual(TEXT("The trash can lid is highlighted together with the body"), TrashLid->GetOverlayMaterial(), Overlay);

	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(Board, Pawn, true);
	TestTrue(TEXT("Valid recipe can cook"), Board->CanCook(Pawn));
	ExpectBoardOverlay(Overlay, TEXT("Focused board is highlighted when the player can combine"));
	AddIngredient(TEXT("GameItems.Ingredients.Vegetable"));
	TestTrue(TEXT("Vegetable recipe can cook"), Board->CanCook(Pawn));
	ExpectBoardOverlay(Overlay, TEXT("Board stays highlighted for the vegetable recipe"));
	AMeropiaCookingItemActor* Ectoplasm = AddIngredient(TEXT("GameItems.Ingredients.Ectoplasm"));
	TestFalse(TEXT("Unsupported vegetable and ectoplasm combination cannot cook"), Board->CanCook(Pawn));
	ExpectBoardOverlay(nullptr, TEXT("Board highlight turns off for an unsupported combination"));
	TestEqual(TEXT("Recipe checks do not consume ingredients"), Held->GetHeldAllItem().Num(), 3);
	Held->TryDiscardItem(Ectoplasm);
	TestEqual(TEXT("Trash can stays highlighted while items remain"), TrashMesh->GetOverlayMaterial(), Overlay);
	TestTrue(TEXT("Discarding incompatible ingredient allows cooking"), Board->CanCook(Pawn));
	ExpectBoardOverlay(Overlay, TEXT("Board highlight returns once the combination is valid"));
	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(Board, Pawn, false);
	ExpectBoardOverlay(nullptr, TEXT("Unfocused board loses overlay"));
	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(Board, Pawn, true);
	ExpectBoardOverlay(Overlay, TEXT("Refocused board is highlighted again"));

	TestTrue(TEXT("Valid interaction starts cooking"), IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Board, Pawn));
	TestEqual(TEXT("Cooking consumes ingredients"), Held->GetHeldAllItem().Num(), 0);
	TestNull(TEXT("Trash can highlight clears when hands become empty"), TrashMesh->GetOverlayMaterial());
	TestNull(TEXT("Trash can lid highlight clears with the body"), TrashLid->GetOverlayMaterial());
	ExpectBoardOverlay(Overlay, TEXT("Board stays highlighted while chopping is in progress"));
	for (int32 Press = 0; Press < 5; ++Press)
	{
		IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Board, Pawn);
	}
	ExpectBoardOverlay(nullptr, TEXT("Board highlight turns off once chopping is done"));
	TestTrue(TEXT("Completed food can still be picked up"), IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Board, Pawn));
	ExpectBoardOverlay(nullptr, TEXT("Board is not highlighted for a player holding finished food"));
	TestEqual(TEXT("Trash can is highlighted again with food in hand"), TrashMesh->GetOverlayMaterial(), Overlay);
	TestTrue(TEXT("Discard interaction works"), IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Trash, Pawn));
	TestEqual(TEXT("Discard removes held food"), Held->GetHeldAllItem().Num(), 0);
	TestNull(TEXT("Trash can highlight clears after discarding"), TrashMesh->GetOverlayMaterial());

	// 포커스가 풀린 뒤에는 들고 있는 아이템이 바뀌어도 하이라이트되지 않는다.
	AddIngredient(TEXT("GameItems.Ingredients.Kimbap"));
	TestEqual(TEXT("Trash can highlights again before unfocus"), TrashMesh->GetOverlayMaterial(), Overlay);
	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(Trash, Pawn, false);
	TestNull(TEXT("Unfocused trash can loses overlay"), TrashMesh->GetOverlayMaterial());
	AddIngredient(TEXT("GameItems.Ingredients.Vegetable"));
	TestNull(TEXT("Unfocused trash can ignores held item changes"), TrashMesh->GetOverlayMaterial());

	// bIgnoreFocus(기본값 true)면 포커스 없이도 로컬 플레이어가 아이템을 1개 이상 들고 있을 때 하이라이트된다.
	Held->ClearHeldItems();
	AMetropiaTrashCanActor* IgnoreFocusTrash = World->SpawnActor<AMetropiaTrashCanActor>();
	IgnoreFocusTrash->FocusOverlayMaterial = Overlay;
	UStaticMeshComponent* IgnoreFocusMesh = IgnoreFocusTrash->FindComponentByClass<UStaticMeshComponent>();
	TestTrue(TEXT("Spawned trash can ignores focus by default"), IgnoreFocusTrash->bIgnoreFocus);
	TestNull(TEXT("Empty hands do not highlight without focus"), IgnoreFocusMesh->GetOverlayMaterial());
	AddIngredient(TEXT("GameItems.Ingredients.Kimbap"));
	TestEqual(TEXT("Holding an item highlights without focus"), IgnoreFocusMesh->GetOverlayMaterial(), Overlay);
	AddIngredient(TEXT("GameItems.Ingredients.Vegetable"));
	TestEqual(TEXT("Still highlighted with several items"), IgnoreFocusMesh->GetOverlayMaterial(), Overlay);
	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(IgnoreFocusTrash, Pawn, true);
	IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(IgnoreFocusTrash, Pawn, false);
	TestEqual(TEXT("Focus changes do not affect the highlight"), IgnoreFocusMesh->GetOverlayMaterial(), Overlay);
	Held->ClearHeldItems();
	TestNull(TEXT("Highlight clears when hands become empty"), IgnoreFocusMesh->GetOverlayMaterial());

	World->EndPlay(EEndPlayReason::Quit);
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaTrashCanEatPulseEnvelopeTest,
	"Metropia.Cooking.TrashCan.EatPulseEnvelope",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaTrashCanEatPulseEnvelopeTest::RunTest(const FString& Parameters)
{
	constexpr float Duration = 0.25f;
	TestEqual(TEXT("Starts at rest"), AMetropiaTrashCanActor::ComputeEatPulseEnvelope(0.f, Duration), 0.f);
	TestEqual(TEXT("Peaks at 30 percent"), AMetropiaTrashCanActor::ComputeEatPulseEnvelope(Duration * 0.3f, Duration), 1.f);
	const float Mid = AMetropiaTrashCanActor::ComputeEatPulseEnvelope(Duration * 0.65f, Duration);
	TestTrue(TEXT("Decays between peak and rest"), Mid > 0.f && Mid < 1.f);
	TestEqual(TEXT("Returns exactly to rest"), AMetropiaTrashCanActor::ComputeEatPulseEnvelope(Duration, Duration), 0.f);
	TestEqual(TEXT("Zero duration is a no-op"), AMetropiaTrashCanActor::ComputeEatPulseEnvelope(0.1f, 0.f), 0.f);
	return true;
}

// 마지막 타격 때 플레이어 손 상태에 따라 완성된 김밥이 제대로 전달되는지 확인한다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCuttingBoardHandOverTest,
	"Metropia.Cooking.CuttingBoard.HandOverFinishedFood",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCuttingBoardHandOverTest::RunTest(const FString& Parameters)
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	AMeropiaCookingCuttingBoardActor* Board = World->SpawnActor<AMeropiaCookingCuttingBoardActor>();
	APawn* Pawn = World->SpawnActor<APawn>();
	USphereComponent* Sphere = NewObject<USphereComponent>(Pawn);
	Pawn->SetRootComponent(Sphere);
	Pawn->AddInstanceComponent(Sphere);
	Sphere->RegisterComponent();
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	LocalPlayer->PlayerController = Controller;
	Controller->Player = LocalPlayer;
	World->AddController(Controller);
	Controller->Possess(Pawn);
	UMeropiaCookingHeldItemComponent* Held = NewObject<UMeropiaCookingHeldItemComponent>(Pawn);
	Pawn->AddInstanceComponent(Held);
	Held->RegisterComponent();

	auto SetTag = [Board](const TCHAR* Name, const TCHAR* Tag)
	{
		*FindFProperty<FStructProperty>(Board->GetClass(), Name)->ContainerPtrToValuePtr<FGameplayTag>(Board)
			= FGameplayTag::RequestGameplayTag(Tag);
	};
	SetTag(TEXT("KimbapIngredientTag"), TEXT("GameItems.Ingredients.Kimbap"));
	SetTag(TEXT("VegetableIngredientTag"), TEXT("GameItems.Ingredients.Vegetable"));
	SetTag(TEXT("MeatIngredientTag"), TEXT("GameItems.Ingredients.Meat"));
	SetTag(TEXT("EctoplasmIngredientTag"), TEXT("GameItems.Ingredients.Ectoplasm"));
	for (const TCHAR* Name : { TEXT("NormalKimbap"), TEXT("VegitableKimbap"), TEXT("MeatKimbap"),
		TEXT("VegitableMeatKimbap"), TEXT("EctoplasmKimbap"), TEXT("MeatEctoplasmKimbap") })
	{
		FindFProperty<FClassProperty>(Board->GetClass(), Name)->SetObjectPropertyValue_InContainer(
			Board, AMeropiaCookingItemActor::StaticClass());
	}
	constexpr int32 ChopPresses = 5;
	FindFProperty<FIntProperty>(Board->GetClass(), TEXT("ChopPressesRequired"))
		->SetPropertyValue_InContainer(Board, ChopPresses);

	auto AddIngredient = [World, Held](const TCHAR* Tag)
	{
		AMeropiaCookingItemActor* Item = World->SpawnActor<AMeropiaCookingItemActor>();
		FInv_ItemManifest& Manifest = Item->GetItemComponent()->GetItemManifestMutable();
		*FindFProperty<FStructProperty>(FInv_ItemManifest::StaticStruct(), TEXT("ItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Manifest) = FGameplayTag::RequestGameplayTag(Tag);
		Held->TryPickUp(Item);
		return Item;
	};
	auto Interact = [Board, Pawn]()
	{
		return IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Board, Pawn);
	};
	auto Chop = [&Interact](const int32 Count)
	{
		for (int32 Press = 0; Press < Count; ++Press)
		{
			Interact();
		}
	};
	// 도마가 만든 완성품은 재료와 달리 종류 태그가 비어 있다.
	auto CountFinishedFood = [Held]()
	{
		int32 Count = 0;
		for (const AMeropiaCookingItemActor* Item : Held->GetHeldAllItem())
		{
			Count += Item->GetItemComponent()->GetItemManifest().GetItemType().IsValid() ? 0 : 1;
		}
		return Count;
	};

	World->InitializeActorsForPlay(FURL());
	World->GetWorldSettings()->NotifyBeginPlay();

	// 1) 연타 중에 재료를 집어도 마지막 타격에서 김밥을 받는다. (버그 재현)
	AddIngredient(TEXT("GameItems.Ingredients.Kimbap"));
	TestTrue(TEXT("Recipe is accepted"), Interact());
	TestTrue(TEXT("Ingredient is placed"), Board->GetState() == EMeropiaCookingCuttingBoardState::IngredientPlaced);
	TestEqual(TEXT("Cooking consumes the ingredients"), Held->GetHeldAllItem().Num(), 0);
	AddIngredient(TEXT("GameItems.Ingredients.Vegetable"));
	Chop(ChopPresses - 1);
	TestTrue(TEXT("Board keeps chopping before the last press"), Board->GetState() == EMeropiaCookingCuttingBoardState::IngredientPlaced);
	Chop(1);
	TestTrue(TEXT("Board is empty after handing over the food"), Board->GetState() == EMeropiaCookingCuttingBoardState::Empty);
	TestEqual(TEXT("Player keeps the ingredient and receives the food"), Held->GetHeldAllItem().Num(), 2);
	TestEqual(TEXT("Finished food is in hand"), CountFinishedFood(), 1);
	Held->ClearHeldItems();

	// 2) 손이 가득 차 있으면 도마 위에서 대기하고, 자리가 나면 가져간다.
	AddIngredient(TEXT("GameItems.Ingredients.Kimbap"));
	TestTrue(TEXT("Recipe is accepted again"), Interact());
	AddIngredient(TEXT("GameItems.Ingredients.Vegetable"));
	AddIngredient(TEXT("GameItems.Ingredients.Meat"));
	AMeropiaCookingItemActor* Ectoplasm = AddIngredient(TEXT("GameItems.Ingredients.Ectoplasm"));
	TestTrue(TEXT("Hands are full"), Held->IsFull());
	Chop(ChopPresses);
	TestTrue(TEXT("Finished food waits on the board"), Board->GetState() == EMeropiaCookingCuttingBoardState::Chopped);
	TestEqual(TEXT("Full hands are untouched"), Held->GetHeldAllItem().Num(), 3);
	TestEqual(TEXT("Food has not been handed over"), CountFinishedFood(), 0);
	TestFalse(TEXT("Full hands cannot take the food"), Interact());
	TestTrue(TEXT("Board keeps waiting"), Board->GetState() == EMeropiaCookingCuttingBoardState::Chopped);
	Held->TryDiscardItem(Ectoplasm);
	TestTrue(TEXT("Food is taken once a slot frees up"), Interact());
	TestTrue(TEXT("Board is empty after taking the waiting food"), Board->GetState() == EMeropiaCookingCuttingBoardState::Empty);
	TestEqual(TEXT("Hands are full again with the food"), Held->GetHeldAllItem().Num(), 3);
	TestEqual(TEXT("Waiting food is in hand"), CountFinishedFood(), 1);
	Held->ClearHeldItems();

	// 3) 대기 중인 김밥을 플레이어가 직접 집어가도 도마가 막히지 않는다.
	AddIngredient(TEXT("GameItems.Ingredients.Kimbap"));
	TestTrue(TEXT("Recipe is accepted a third time"), Interact());
	AddIngredient(TEXT("GameItems.Ingredients.Vegetable"));
	AddIngredient(TEXT("GameItems.Ingredients.Meat"));
	AMeropiaCookingItemActor* Ectoplasm2 = AddIngredient(TEXT("GameItems.Ingredients.Ectoplasm"));
	Chop(ChopPresses);
	TestTrue(TEXT("Finished food waits on the board again"), Board->GetState() == EMeropiaCookingCuttingBoardState::Chopped);
	Held->TryDiscardItem(Ectoplasm2);
	AMeropiaCookingItemActor* WaitingFood = nullptr;
	for (TActorIterator<AMeropiaCookingItemActor> It(World); It; ++It)
	{
		const UInv_ItemComponent* ItemComponent = It->GetItemComponent();
		if (!It->GetHoldingComponent() && IsValid(ItemComponent) && !ItemComponent->GetItemManifest().GetItemType().IsValid())
		{
			WaitingFood = *It;
			break;
		}
	}
	if (TestNotNull(TEXT("Waiting food actor exists"), WaitingFood))
	{
		TestTrue(TEXT("Player picks the food up directly"), IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(WaitingFood, Pawn));
		TestFalse(TEXT("Board rejects once the food is gone"), Interact());
		TestTrue(TEXT("Board resets instead of staying stuck"), Board->GetState() == EMeropiaCookingCuttingBoardState::Empty);
	}

	World->EndPlay(EEndPlayReason::Quit);
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

// ChopCompleteDelay가 있으면 마지막 타격 뒤 김밥이 도마 위에 남아 있다가 지연이 끝나야 손으로 넘어가는지 확인한다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCuttingBoardChopCompleteDelayTest,
	"Metropia.Cooking.CuttingBoard.ChopCompleteDelay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCuttingBoardChopCompleteDelayTest::RunTest(const FString& Parameters)
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	AMeropiaCookingCuttingBoardActor* Board = World->SpawnActor<AMeropiaCookingCuttingBoardActor>();
	APawn* Pawn = World->SpawnActor<APawn>();
	USphereComponent* Sphere = NewObject<USphereComponent>(Pawn);
	Pawn->SetRootComponent(Sphere);
	Pawn->AddInstanceComponent(Sphere);
	Sphere->RegisterComponent();
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	LocalPlayer->PlayerController = Controller;
	Controller->Player = LocalPlayer;
	World->AddController(Controller);
	Controller->Possess(Pawn);
	UMeropiaCookingHeldItemComponent* Held = NewObject<UMeropiaCookingHeldItemComponent>(Pawn);
	Pawn->AddInstanceComponent(Held);
	Held->RegisterComponent();

	auto SetTag = [Board](const TCHAR* Name, const TCHAR* Tag)
	{
		*FindFProperty<FStructProperty>(Board->GetClass(), Name)->ContainerPtrToValuePtr<FGameplayTag>(Board)
			= FGameplayTag::RequestGameplayTag(Tag);
	};
	SetTag(TEXT("KimbapIngredientTag"), TEXT("GameItems.Ingredients.Kimbap"));
	SetTag(TEXT("VegetableIngredientTag"), TEXT("GameItems.Ingredients.Vegetable"));
	SetTag(TEXT("MeatIngredientTag"), TEXT("GameItems.Ingredients.Meat"));
	SetTag(TEXT("EctoplasmIngredientTag"), TEXT("GameItems.Ingredients.Ectoplasm"));
	for (const TCHAR* Name : { TEXT("NormalKimbap"), TEXT("VegitableKimbap"), TEXT("MeatKimbap"),
		TEXT("VegitableMeatKimbap"), TEXT("EctoplasmKimbap"), TEXT("MeatEctoplasmKimbap") })
	{
		FindFProperty<FClassProperty>(Board->GetClass(), Name)->SetObjectPropertyValue_InContainer(
			Board, AMeropiaCookingItemActor::StaticClass());
	}
	constexpr int32 ChopPresses = 3;
	constexpr float Delay = 0.5f;
	FindFProperty<FIntProperty>(Board->GetClass(), TEXT("ChopPressesRequired"))
		->SetPropertyValue_InContainer(Board, ChopPresses);
	FindFProperty<FFloatProperty>(Board->GetClass(), TEXT("ChopCompleteDelay"))
		->SetPropertyValue_InContainer(Board, Delay);

	auto AddIngredient = [World, Held](const TCHAR* Tag)
	{
		AMeropiaCookingItemActor* Item = World->SpawnActor<AMeropiaCookingItemActor>();
		FInv_ItemManifest& Manifest = Item->GetItemComponent()->GetItemManifestMutable();
		*FindFProperty<FStructProperty>(FInv_ItemManifest::StaticStruct(), TEXT("ItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Manifest) = FGameplayTag::RequestGameplayTag(Tag);
		Held->TryPickUp(Item);
		return Item;
	};
	auto Interact = [Board, Pawn]()
	{
		return IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Board, Pawn);
	};
	auto CountFinishedFood = [Held]()
	{
		int32 Count = 0;
		for (const AMeropiaCookingItemActor* Item : Held->GetHeldAllItem())
		{
			Count += Item->GetItemComponent()->GetItemManifest().GetItemType().IsValid() ? 0 : 1;
		}
		return Count;
	};

	World->InitializeActorsForPlay(FURL());
	World->GetWorldSettings()->NotifyBeginPlay();

	AddIngredient(TEXT("GameItems.Ingredients.Kimbap"));
	TestTrue(TEXT("Recipe is accepted"), Interact());
	for (int32 Press = 0; Press < ChopPresses; ++Press)
	{
		Interact();
	}

	// 마지막 타격 직후: 김밥은 도마 위에 남고 아직 손에 없다.
	TestTrue(TEXT("Board waits in Finishing after the last press"), Board->GetState() == EMeropiaCookingCuttingBoardState::Finishing);
	TestEqual(TEXT("Food is not handed over yet"), CountFinishedFood(), 0);
	TestEqual(TEXT("Hand is still empty"), Held->GetHeldAllItem().Num(), 0);
	TestFalse(TEXT("Presses are ignored while finishing"), Interact());
	TestTrue(TEXT("Board is still Finishing after an ignored press"), Board->GetState() == EMeropiaCookingCuttingBoardState::Finishing);
	TestEqual(TEXT("Food is still not handed over"), CountFinishedFood(), 0);

	// 지연이 끝나면 김밥이 손으로 넘어가고 도마가 빈다.
	World->GetTimerManager().Tick(Delay + 0.1f);
	TestTrue(TEXT("Board is empty after the delay"), Board->GetState() == EMeropiaCookingCuttingBoardState::Empty);
	TestEqual(TEXT("Food is in hand after the delay"), CountFinishedFood(), 1);

	World->EndPlay(EEndPlayReason::Quit);
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
