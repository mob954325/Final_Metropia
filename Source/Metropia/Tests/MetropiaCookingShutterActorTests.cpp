#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Metropia/Actor/Cooking/MetropiaCookingShutterActor.h"
#include "UObject/UnrealType.h"

namespace MetropiaCookingShutterActorTests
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingShutterActorToggleTest,
	"Metropia.Cooking.Shutter.TogglesRenderingAndCollisionTogether",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingShutterActorToggleTest::RunTest(const FString& Parameters)
{
	MetropiaCookingShutterActorTests::FScopedWorld Fixture;
	AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	UStaticMeshComponent* Mesh = Shutter->GetShutterMesh();
	if (!TestNotNull(TEXT("Shutter owns its mesh component"), Mesh))
	{
		return false;
	}

	Shutter->SetShutterActive(false);
	TestFalse(TEXT("Deactivated shutter reports inactive"), Shutter->IsShutterActive());
	TestTrue(TEXT("Deactivated shutter hides the mesh in game"), Mesh->bHiddenInGame);
	TestEqual(TEXT("Deactivated shutter has no collision"), Mesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);

	Shutter->SetShutterActive(true);
	TestTrue(TEXT("Activated shutter reports active"), Shutter->IsShutterActive());
	TestFalse(TEXT("Activated shutter shows the mesh in game"), Mesh->bHiddenInGame);
	TestEqual(TEXT("Activated shutter collides again"), Mesh->GetCollisionEnabled(), ECollisionEnabled::QueryAndPhysics);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingShutterActorInitialStateTest,
	"Metropia.Cooking.Shutter.StartsActiveAndBeginPlayDoesNotChangeState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingShutterActorInitialStateTest::RunTest(const FString& Parameters)
{
	MetropiaCookingShutterActorTests::FScopedWorld Fixture;

	AMetropiaCookingShutterActor* Default = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	TestTrue(TEXT("Shutter is active by default"), Default->IsShutterActive());
	TestFalse(TEXT("Active shutter is rendered"), Default->GetShutterMesh()->bHiddenInGame);
	Default->DispatchBeginPlay();
	TestTrue(TEXT("BeginPlay keeps the default active state"), Default->IsShutterActive());

	// 시작 상태는 스포너가 정하므로 셔터의 BeginPlay가 먼저 정해진 상태를 덮어쓰면 안 된다.
	AMetropiaCookingShutterActor* Inactive = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Inactive->SetShutterActive(false);
	Inactive->DispatchBeginPlay();
	TestFalse(TEXT("BeginPlay does not reactivate a deactivated shutter"), Inactive->IsShutterActive());
	TestTrue(TEXT("Deactivated shutter stays hidden after BeginPlay"), Inactive->GetShutterMesh()->bHiddenInGame);
	TestEqual(TEXT("Deactivated shutter stays without collision after BeginPlay"),
		Inactive->GetShutterMesh()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	return true;
}

#endif
