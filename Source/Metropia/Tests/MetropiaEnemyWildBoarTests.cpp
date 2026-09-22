#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyStatsDataAsset.h"
#include "Metropia/Enemy/MetropiaEnemyWildBoar.h"
#include "UObject/Script.h"
#include "UObject/UnrealType.h"

namespace MetropiaEnemyWildBoarTests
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

void SetStatsData(AMetropiaEnemyWildBoar* WildBoar, UMetropiaEnemyStatsDataAsset* StatsData)
{
	FObjectPropertyBase* StatsProperty = FindFProperty<FObjectPropertyBase>(
		AMetropiaEnemyCharacterBase::StaticClass(), TEXT("AIData"));
	StatsProperty->SetObjectPropertyValue_InContainer(WildBoar, StatsData);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildBoarStartRushTest,
	"Metropia.Enemy.WildBoar.StartRushEnablesHitBoxAndUsesRushSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWildBoarStartRushTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyWildBoarTests::FScopedWorld TestWorld;
	AMetropiaEnemyWildBoar* WildBoar = TestWorld.World->SpawnActor<AMetropiaEnemyWildBoar>();
	if (!TestNotNull(TEXT("Wild boar spawned"), WildBoar))
	{
		return false;
	}

	UBoxComponent* RushBox = WildBoar->FindComponentByClass<UBoxComponent>();
	if (!TestNotNull(TEXT("Rush hit box exists"), RushBox))
	{
		return false;
	}

	WildBoar->SetMaxSpeed(125.f);
	WildBoar->StartRush();

	TestEqual(TEXT("Rush enables query collision"), RushBox->GetCollisionEnabled(), ECollisionEnabled::QueryOnly);
	TestEqual(TEXT("Rush uses configured rush speed"), WildBoar->GetCharacterMovement()->MaxWalkSpeed, 1000.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildBoarStopRushTest,
	"Metropia.Enemy.WildBoar.StopRushDisablesHitBoxAndRestoresChaseSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWildBoarStopRushTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyWildBoarTests::FScopedWorld TestWorld;
	AMetropiaEnemyWildBoar* WildBoar = TestWorld.World->SpawnActor<AMetropiaEnemyWildBoar>();
	if (!TestNotNull(TEXT("Wild boar spawned"), WildBoar))
	{
		return false;
	}

	UBoxComponent* RushBox = WildBoar->FindComponentByClass<UBoxComponent>();
	if (!TestNotNull(TEXT("Rush hit box exists"), RushBox))
	{
		return false;
	}

	UMetropiaEnemyStatsDataAsset* StatsData = NewObject<UMetropiaEnemyStatsDataAsset>();
	StatsData->EnemyStats.ChaseMoveSpeed = 275.f;
	MetropiaEnemyWildBoarTests::SetStatsData(WildBoar, StatsData);
	RushBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	WildBoar->SetMaxSpeed(1000.f);

	WildBoar->StopRush();

	TestEqual(TEXT("Stopping rush disables collision"), RushBox->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestEqual(TEXT("Stopping rush restores chase speed"), WildBoar->GetCharacterMovement()->MaxWalkSpeed, 275.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildBoarRushOverlapTest,
	"Metropia.Enemy.WildBoar.RushOverlapLaunchesPlayerOppositeFacingDirection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWildBoarRushOverlapTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyWildBoarTests::FScopedWorld TestWorld;
	AMetropiaEnemyWildBoar* WildBoar = TestWorld.World->SpawnActor<AMetropiaEnemyWildBoar>();
	AMetropiaCharacter* Player = TestWorld.World->SpawnActor<AMetropiaCharacter>(
		FVector::ZeroVector, FRotator(0.f, 90.f, 0.f));
	if (!TestNotNull(TEXT("Wild boar spawned"), WildBoar)
		|| !TestNotNull(TEXT("Player spawned"), Player))
	{
		return false;
	}

	UCharacterMovementComponent* PlayerMovement = Player->GetCharacterMovement();
	PlayerMovement->Activate(true);
	PlayerMovement->SetMovementMode(MOVE_Walking);
	WildBoar->OnRushBoxOverlapBegin(nullptr, Player, nullptr, 0, false, FHitResult());

	const FVector ExpectedLaunchVelocity(0.f, -1000.f, 0.f);
	TestTrue(TEXT("Player is launched opposite its facing direction"),
		PlayerMovement->PendingLaunchVelocity.Equals(ExpectedLaunchVelocity, 0.1f));
	return true;
}

#endif
