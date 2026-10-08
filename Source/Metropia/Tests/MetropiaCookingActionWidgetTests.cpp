#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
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

#endif
