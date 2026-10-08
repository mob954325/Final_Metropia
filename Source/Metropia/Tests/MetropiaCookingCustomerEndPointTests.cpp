#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Components/SplineComponent.h"
#include "AIController.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"

#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"

namespace MetropiaCookingCustomerEndPointTests
{
struct FScopedWorld
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);

	FScopedWorld()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	}

	~FScopedWorld()
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerEndPointFallbackTest,
	"Metropia.Cooking.CustomerSpawner.EndPoints.HandlesInvalidPointsAndLegacyFallback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerEndPointFallbackTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerEndPointTests::FScopedWorld TestWorld;
	AMetropiaCookingCustomerSpawner* Spawner = TestWorld.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	ATargetPoint* LegacyPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	ATargetPoint* DestroyedPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	ATargetPoint* ValidPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	DestroyedPoint->Destroy();

	TestNull(TEXT("No configured exit returns null"), Spawner->GetRandomEndPoint());
	Spawner->DespawnSceneComponent = LegacyPoint;
	TestTrue(TEXT("Empty array keeps the existing exit"), Spawner->GetRandomEndPoint() == LegacyPoint);
	Spawner->EndPoints = {nullptr, DestroyedPoint};
	TestTrue(TEXT("Invalid array entries use the existing exit"), Spawner->GetRandomEndPoint() == LegacyPoint);
	Spawner->EndPoints.Add(ValidPoint);
	TestTrue(TEXT("Valid array exit takes priority over the existing exit"), Spawner->GetRandomEndPoint() == ValidPoint);
	Spawner->DespawnSceneComponent = nullptr;
	TestTrue(TEXT("Array exit works without the existing exit"), Spawner->GetRandomEndPoint() == ValidPoint);
	ValidPoint->Destroy();
	TestNull(TEXT("Destroyed array exits are excluded"), Spawner->GetRandomEndPoint());
	Spawner->DespawnSceneComponent = DestroyedPoint;
	TestNull(TEXT("Destroyed existing exit is excluded"), Spawner->GetRandomEndPoint());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerRandomEndPointTest,
	"Metropia.Cooking.CustomerSpawner.EndPoints.SelectsAmongMultipleValidPoints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerRandomEndPointTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerEndPointTests::FScopedWorld TestWorld;
	AMetropiaCookingCustomerSpawner* Spawner = TestWorld.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	ATargetPoint* FirstPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	ATargetPoint* SecondPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	Spawner->DespawnSceneComponent = TestWorld.World->SpawnActor<ATargetPoint>();
	Spawner->EndPoints = {FirstPoint, nullptr, SecondPoint};

	bool bSelectedFirst = false;
	bool bSelectedSecond = false;
	for (int32 Attempt = 0; Attempt < 256; ++Attempt)
	{
		ATargetPoint* SelectedPoint = Spawner->GetRandomEndPoint();
		TestTrue(TEXT("Selection always belongs to the valid array entries"),
			SelectedPoint == FirstPoint || SelectedPoint == SecondPoint);
		bSelectedFirst |= SelectedPoint == FirstPoint;
		bSelectedSecond |= SelectedPoint == SecondPoint;
	}
	TestTrue(TEXT("First exit can be selected"), bSelectedFirst);
	TestTrue(TEXT("Second exit can be selected"), bSelectedSecond);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnEndPointTest,
	"Metropia.Cooking.CustomerSpawner.EndPoints.AssignsExitPerSpawnedCustomer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnEndPointTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerEndPointTests::FScopedWorld TestWorld;
	AMetropiaCookingCustomerSpawner* Spawner = TestWorld.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	AMetropiaTrainTrailActor* WaitSplineActor = TestWorld.World->SpawnActor<AMetropiaTrainTrailActor>();
	ATargetPoint* FirstPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	ATargetPoint* SecondPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	const FVector FirstExit(1000.f, 2000.f, 0.f);
	const FVector SecondExit(-1000.f, -2000.f, 0.f);
	FirstPoint->SetActorLocation(FirstExit);
	SecondPoint->SetActorLocation(SecondExit);
	WaitSplineActor->TrainFollowLine->ClearSplinePoints(false);
	WaitSplineActor->TrainFollowLine->AddSplinePoint(FVector::ZeroVector, ESplineCoordinateSpace::Local, false);
	WaitSplineActor->TrainFollowLine->AddSplinePoint(FVector(200.f, 0.f, 0.f), ESplineCoordinateSpace::Local, false);
	WaitSplineActor->TrainFollowLine->UpdateSpline();
	Spawner->CustomerClass = AMetropiaCookingCustomerCharacter::StaticClass();
	Spawner->SpawnSceneComponent = TestWorld.World->SpawnActor<ATargetPoint>();
	Spawner->WaitSplineActor = WaitSplineActor;
	FMetropiaCookingOrderDef Order;
	Order.ItemActor = AMetropiaItemActor::StaticClass();
	Spawner->CookingOrders.Add(Order);

	// 테스트용 주문 아이콘과 AI 설정은 종료 시 클래스 기본값으로 복원한다.
	FInv_ItemManifest& Manifest = GetMutableDefault<AMetropiaItemActor>()->GetItemComponent()->GetItemManifestMutable();
	TGuardValue<FInv_ItemManifest> ManifestGuard(Manifest, FInv_ItemManifest());
	Manifest.GetFragmentsMutable().Add(TInstancedStruct<FInv_ItemFragment>::Make<FInv_ImageFragment>());
	TGuardValue<TSubclassOf<AController>> AIClassGuard(
		GetMutableDefault<AMetropiaCookingCustomerCharacter>()->AIControllerClass, AAIController::StaticClass());
	TestWorld.World->InitializeActorsForPlay(FURL());

	Spawner->EndPoints = {nullptr, FirstPoint};
	Spawner->bSpawningActive = true;
	Spawner->SpawnNextCustomer();
	if (!TestEqual(TEXT("First customer spawns without a legacy exit"), Spawner->SpawnedCustomers.Num(), 1))
	{
		return false;
	}
	AMetropiaCookingCustomerCharacter* FirstCustomer = Spawner->SpawnedCustomers[0];
	TestEqual(TEXT("First customer receives the selected exit location"), FirstCustomer->GetReturnPosition(), FirstExit);

	Spawner->EndPoints = {SecondPoint};
	Spawner->bSpawningActive = true;
	Spawner->SpawnNextCustomer();
	if (!TestEqual(TEXT("Second customer spawns"), Spawner->SpawnedCustomers.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("Next spawn selects from the current exits"), Spawner->SpawnedCustomers[1]->GetReturnPosition(), SecondExit);
	TestEqual(TEXT("Previous customer keeps its assigned exit"), FirstCustomer->GetReturnPosition(), FirstExit);
	TestEqual(TEXT("Both customers complete the spawn flow"), Spawner->RoundSpawnCount, 2);
	return true;
}

#endif
