#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Components/SplineComponent.h"

#include "Metropia/Actor/Cooking/MetropiaCookingOrderType.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"

// SpawnNextCustomer and its state are intentionally private; expose them only to
// this automation test translation unit so the test can exercise the real flow.
#define private public
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#undef private

namespace MetropiaCookingCustomerSpawnerTests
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
		if (World)
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerCapacityTest,
	"Metropia.Cooking.CustomerSpawner.StopsAtConfiguredCapacity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerCapacityTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerTests::FScopedWorld TestWorld;
	AMetropiaCookingCustomerSpawner* Spawner =
		TestWorld.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	AMetropiaTrainTrailActor* WaitSplineActor =
		TestWorld.World->SpawnActor<AMetropiaTrainTrailActor>();
	ATargetPoint* SpawnPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	ATargetPoint* DespawnPoint = TestWorld.World->SpawnActor<ATargetPoint>();

	TestNotNull(TEXT("Spawner spawned"), Spawner);
	TestNotNull(TEXT("Wait spline actor spawned"), WaitSplineActor);
	if (!Spawner || !WaitSplineActor)
	{
		return false;
	}

	WaitSplineActor->TrainFollowLine->ClearSplinePoints(false);
	WaitSplineActor->TrainFollowLine->AddSplinePoint(
		FVector::ZeroVector, ESplineCoordinateSpace::Local, false);
	WaitSplineActor->TrainFollowLine->UpdateSpline();

	Spawner->CustomerClass = AMetropiaCookingCustomerCharacter::StaticClass();
	Spawner->SpawnSceneComponent = SpawnPoint;
	Spawner->DespawnSceneComponent = DespawnPoint;
	Spawner->WaitSplineActor = WaitSplineActor;

	FMetropiaCookingOrderDef Order;
	Order.ItemActor = AMetropiaItemActor::StaticClass();
	Spawner->CookingOrders.Add(Order);

	// One wait spline point is the entire configured capacity. Simulate that
	// point already being occupied without depending on character setup.
	Spawner->SpawnedCustomers.Add(nullptr);
	Spawner->StartSpawning();

	TestFalse(TEXT("Spawning stops when customer capacity is reached"),
		Spawner->bSpawningActive);
	TestEqual(TEXT("Capacity check prevents an additional customer"),
		Spawner->SpawnedCustomers.Num(), 1);
	return true;
}

#endif
