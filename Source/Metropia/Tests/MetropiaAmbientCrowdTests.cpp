#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animation/AnimSequence.h"
#include "Engine/Engine.h"
#include "UObject/Package.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SplineComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/CrowdFollowingComponent.h"
#include "Metropia/AI/MetropiaAmbientAgentController.h"
#include "Metropia/Actor/Cooking/MetropiaAmbientCrowdActor.h"
#include "Metropia/Actor/Cooking/MetropiaAmbientWalkerActor.h"

namespace MetropiaAmbientCrowdTests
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

// X축 방향 길이 1000cm의 직선 경로, 속도 500cm/s 고정, 좌우 오프셋 없음으로 맞춘 매니저를 만든다.
constexpr float PathLength = 1000.f;
constexpr float Tolerance = 1.f;

// 워커는 발이 스플라인 위에 오도록 캡슐 중심을 그 위로 올려 놓는다. 스플라인 위치에서 캡슐 중심 위치를 구한다.
FVector AtFeet(const FVector& FootLocation)
{
	return FootLocation + FVector(0.f, 0.f, GetDefault<AMetropiaAmbientWalkerActor>()->GetFootOffsetZ());
}

AMetropiaAmbientCrowdActor* SpawnCrowd(UWorld* World, int32 MaxWalkers, bool bWithWalkerClass = true)
{
	AMetropiaAmbientCrowdActor* Crowd = World->SpawnActor<AMetropiaAmbientCrowdActor>();
	// 스플라인 직접 이동을 검증하는 테스트가 기본이다. Detour Crowd 모드는 각 테스트가 직접 켠다.
	Crowd->bUseNavCrowd = false;
	Crowd->WalkPath->SetSplinePoints({FVector::ZeroVector, FVector(PathLength, 0.f, 0.f)}, ESplineCoordinateSpace::Local);
	Crowd->MaxWalkers = MaxWalkers;
	Crowd->WalkSpeedMin = 500.f;
	Crowd->WalkSpeedMax = 500.f;
	Crowd->LateralOffsetRange = 0.f;
	if (bWithWalkerClass)
	{
		Crowd->WalkerClasses.Add(AMetropiaAmbientWalkerActor::StaticClass());
	}
	return Crowd;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientCrowdSpawnTest,
	"Metropia.Cooking.AmbientCrowd.Spawn.RespectsWalkerClassesCapacityAndAlternatesDirection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientCrowdSpawnTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;

	AMetropiaAmbientCrowdActor* NoClassCrowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 3, false);
	TestNull(TEXT("No walker class spawns nobody"), NoClassCrowd->SpawnWalker());
	NoClassCrowd->WalkerClasses.Add(nullptr);
	TestNull(TEXT("Null walker class entries are ignored"), NoClassCrowd->SpawnWalker());

	AMetropiaAmbientCrowdActor* Crowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 2);
	AMetropiaAmbientWalkerActor* First = Crowd->SpawnWalker();
	AMetropiaAmbientWalkerActor* Second = Crowd->SpawnWalker();
	TestNotNull(TEXT("First walker spawns"), First);
	TestNotNull(TEXT("Second walker spawns"), Second);
	TestNull(TEXT("Spawning past MaxWalkers is refused"), Crowd->SpawnWalker());
	TestEqual(TEXT("Active walker count matches the cap"), Crowd->GetActiveWalkerCount(), 2);

	if (First && Second)
	{
		TestTrue(TEXT("First walker starts at the path start"),
			First->GetActorLocation().Equals(MetropiaAmbientCrowdTests::AtFeet(FVector::ZeroVector), MetropiaAmbientCrowdTests::Tolerance));
		TestTrue(TEXT("Second walker starts at the opposite end"),
			Second->GetActorLocation().Equals(
				MetropiaAmbientCrowdTests::AtFeet(FVector(MetropiaAmbientCrowdTests::PathLength, 0.f, 0.f)),
				MetropiaAmbientCrowdTests::Tolerance));
		TestTrue(TEXT("First walker faces along the path"),
			FMath::IsNearlyEqual(First->GetActorRotation().Yaw, 0.0, 0.1));
		TestTrue(TEXT("Second walker faces back along the path"),
			FMath::IsNearlyEqual(FMath::Abs(Second->GetActorRotation().Yaw), 180.0, 0.1));
		TestTrue(TEXT("Spawned walkers are shown"), First->IsActive() && Second->IsActive());
		TestFalse(TEXT("Shown walkers are not hidden"), First->IsHidden());
		TestEqual(TEXT("A fresh walker is activated once"), First->GetActivationCount(), 1);
	}

	AMetropiaAmbientCrowdActor* ZeroCapCrowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 0);
	TestNull(TEXT("MaxWalkers of zero spawns nobody"), ZeroCapCrowd->SpawnWalker());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientCrowdWalkTest,
	"Metropia.Cooking.AmbientCrowd.Walk.FollowsPathWithLateralOffset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientCrowdWalkTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientCrowdActor* Crowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 2);

	TestTrue(TEXT("Path length follows the spline"),
		FMath::IsNearlyEqual(Crowd->GetPathLength(), MetropiaAmbientCrowdTests::PathLength, MetropiaAmbientCrowdTests::Tolerance));

	const FVector ForwardMid = Crowd->GetWalkerTransform(500.f, 0.f, false).GetLocation();
	TestTrue(TEXT("Forward walker is halfway after 500cm"),
		ForwardMid.Equals(FVector(500.f, 0.f, 0.f), MetropiaAmbientCrowdTests::Tolerance));

	const FVector ReverseQuarter = Crowd->GetWalkerTransform(250.f, 0.f, true).GetLocation();
	TestTrue(TEXT("Reverse walker counts distance from the path end"),
		ReverseQuarter.Equals(FVector(750.f, 0.f, 0.f), MetropiaAmbientCrowdTests::Tolerance));

	TestTrue(TEXT("Positive offset is on the right of a forward walker"),
		FMath::IsNearlyEqual(Crowd->GetWalkerTransform(500.f, 50.f, false).GetLocation().Y, 50.0, 1.0));
	TestTrue(TEXT("Positive offset is on the right of a reverse walker"),
		FMath::IsNearlyEqual(Crowd->GetWalkerTransform(500.f, 50.f, true).GetLocation().Y, -50.0, 1.0));

	AMetropiaAmbientWalkerActor* Walker = Crowd->SpawnWalker();
	Crowd->AdvanceWalkers(1.f);
	if (TestNotNull(TEXT("Walker spawns"), Walker))
	{
		TestTrue(TEXT("Walker moves speed * delta along the path"),
			Walker->GetActorLocation().Equals(MetropiaAmbientCrowdTests::AtFeet(FVector(500.f, 0.f, 0.f)),
				MetropiaAmbientCrowdTests::Tolerance));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientCrowdRecycleTest,
	"Metropia.Cooking.AmbientCrowd.Recycle.ReusesWalkersThatReachedTheEnd",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientCrowdRecycleTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientCrowdActor* Crowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 1);

	AMetropiaAmbientWalkerActor* Walker = Crowd->SpawnWalker();
	if (!TestNotNull(TEXT("Walker spawns"), Walker))
	{
		return false;
	}

	Crowd->AdvanceWalkers(1.f);
	TestEqual(TEXT("Walker is still walking midway"), Crowd->GetActiveWalkerCount(), 1);

	Crowd->AdvanceWalkers(1.5f);
	TestEqual(TEXT("Walker that reached the end leaves the active list"), Crowd->GetActiveWalkerCount(), 0);
	TestEqual(TEXT("Walker waits in the pool"), Crowd->PooledWalkers.Num(), 1);
	TestFalse(TEXT("Pooled walker is inactive"), Walker->IsActive());
	TestTrue(TEXT("Pooled walker is hidden"), Walker->IsHidden());

	AMetropiaAmbientWalkerActor* Reused = Crowd->SpawnWalker();
	TestTrue(TEXT("Next spawn reuses the pooled walker instead of creating one"), Reused == Walker);
	TestTrue(TEXT("Reused walker is shown again"), Walker->IsActive());
	TestEqual(TEXT("Reuse activates the walker again so the blueprint can re-randomize"), Walker->GetActivationCount(), 2);
	TestEqual(TEXT("Reused walker is walking"), Crowd->GetActiveWalkerCount(), 1);
	TestEqual(TEXT("Pool is empty after reuse"), Crowd->PooledWalkers.Num(), 0);

	Crowd->StopCrowd();
	TestEqual(TEXT("StopCrowd returns every walker to the pool"), Crowd->GetActiveWalkerCount(), 0);
	TestEqual(TEXT("StopCrowd keeps walkers pooled for reuse"), Crowd->PooledWalkers.Num(), 1);
	TestFalse(TEXT("StopCrowd deactivates walkers"), Walker->IsActive());

	// 풀에 쉬는 워커가 있어도 전체 수는 MaxWalkers를 넘지 않는다.
	AMetropiaAmbientCrowdActor* CappedCrowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 2);
	CappedCrowd->SpawnWalker();
	CappedCrowd->SpawnWalker();
	CappedCrowd->AdvanceWalkers(3.f);
	TestEqual(TEXT("Both walkers are pooled after finishing"), CappedCrowd->PooledWalkers.Num(), 2);
	CappedCrowd->SpawnWalker();
	TestTrue(TEXT("Active plus pooled never exceeds MaxWalkers"),
		CappedCrowd->GetActiveWalkerCount() + CappedCrowd->PooledWalkers.Num() <= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientWalkerDefaultsTest,
	"Metropia.Cooking.AmbientCrowd.Walker.StartsHiddenWithoutCollisionAndFollowsMeshWithOutline",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientWalkerDefaultsTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientWalkerActor* Walker = TestWorld.World->SpawnActor<AMetropiaAmbientWalkerActor>();

	TestTrue(TEXT("Walker starts hidden until the crowd activates it"), Walker->IsHidden());
	TestFalse(TEXT("Walker starts inactive"), Walker->IsActive());
	TestFalse(TEXT("Walker has actor collision disabled"), Walker->GetActorEnableCollision());
	TestFalse(TEXT("Walker can never tick"), Walker->PrimaryActorTick.bCanEverTick);

	if (TestNotNull(TEXT("Walker mesh exists"), Walker->GetWalkerMesh()) && TestNotNull(TEXT("Walker outline exists"), Walker->GetWalkerOutline()))
	{
		TestEqual(TEXT("Outline follows the walker mesh pose"),
			Walker->GetWalkerOutline()->LeaderPoseComponent.Get(), static_cast<USkinnedMeshComponent*>(Walker->GetWalkerMesh()));
		TestEqual(TEXT("Mesh has no collision"), Walker->GetWalkerMesh()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	}

	Walker->SetActive(true);
	TestFalse(TEXT("Activated walker is shown"), Walker->IsHidden());
	TestEqual(TEXT("Activation is counted"), Walker->GetActivationCount(), 1);
	Walker->SetActive(false);
	TestTrue(TEXT("Deactivated walker is hidden"), Walker->IsHidden());
	TestEqual(TEXT("Deactivation is not counted as an activation"), Walker->GetActivationCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientWalkerHatTest,
	"Metropia.Cooking.AmbientCrowd.Walker.HatFollowsSpawnChanceOnEveryActivation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientWalkerHatTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientWalkerActor* Walker = TestWorld.World->SpawnActor<AMetropiaAmbientWalkerActor>();

	// 모자 컴포넌트가 없으면 확률 1이어도 쓰지 않은 것으로 본다.
	Walker->HatSpawnChance = 1.f;
	Walker->SetActive(true);
	TestFalse(TEXT("A walker without hat components never wears a hat"), Walker->IsWearingHat());
	Walker->SetActive(false);

	// 메시 에셋이 없는 컴포넌트와 본 메시/외곽선은 모자로 찾지 않는다.
	USkeletalMeshComponent* Hat = NewObject<USkeletalMeshComponent>(Walker, TEXT("TestHat"));
	Hat->SetupAttachment(Walker->GetRootComponent());
	Hat->RegisterComponent();
	Walker->CollectHatComponents();
	TestEqual(TEXT("Components that do not use the hat mesh are not hats"), Walker->HatComponents.Num(), 0);

	// 찾은 모자는 확률에 따라 켜질 때마다 보이거나 숨는다.
	Walker->HatComponents.Add(Hat);
	Walker->HatSpawnChance = 0.f;
	Walker->SetActive(true);
	TestFalse(TEXT("Zero chance never wears the hat"), Walker->IsWearingHat());
	TestFalse(TEXT("Zero chance hides the hat component"), Hat->IsVisible());
	Walker->SetActive(false);

	Walker->HatSpawnChance = 1.f;
	Walker->SetActive(true);
	TestTrue(TEXT("Full chance always wears the hat"), Walker->IsWearingHat());
	TestTrue(TEXT("Full chance shows the hat component again after reuse"), Hat->IsVisible());
	Walker->SetActive(false);

	Walker->HatSpawnChance = 0.5f;
	bool bWore = false;
	bool bSkipped = false;
	for (int32 Attempt = 0; Attempt < 256; ++Attempt)
	{
		Walker->SetActive(true);
		bWore |= Walker->IsWearingHat();
		bSkipped |= !Walker->IsWearingHat();
		TestEqual(TEXT("Hat visibility matches the roll"), Hat->IsVisible(), Walker->IsWearingHat());
		Walker->SetActive(false);
	}
	TestTrue(TEXT("Half chance can wear the hat"), bWore);
	TestTrue(TEXT("Half chance can skip the hat"), bSkipped);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientWalkerWalkAnimationTest,
	"Metropia.Cooking.AmbientCrowd.Walker.PicksOneWalkAnimationPerActivation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientWalkerWalkAnimationTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientWalkerActor* Walker = TestWorld.World->SpawnActor<AMetropiaAmbientWalkerActor>();

	UAnimSequence* Fallback = NewObject<UAnimSequence>(GetTransientPackage(), TEXT("WalkFallback"));
	UAnimSequence* WalkA = NewObject<UAnimSequence>(GetTransientPackage(), TEXT("WalkA"));
	UAnimSequence* WalkB = NewObject<UAnimSequence>(GetTransientPackage(), TEXT("WalkB"));
	UAnimSequence* WalkC = NewObject<UAnimSequence>(GetTransientPackage(), TEXT("WalkC"));
	Walker->MoveAnimation = Fallback;

	// 후보가 없으면 기존 MoveAnimation을 쓴다.
	Walker->SetActive(true);
	TestEqual(TEXT("No candidates keeps the move animation"), Walker->GetActiveMoveAnimation(), static_cast<UAnimSequenceBase*>(Fallback));
	Walker->SetActive(false);

	// 비어 있는 항목은 건너뛰고, 켜질 때마다 후보 중 하나를 고른다.
	Walker->WalkAnimations = {WalkA, nullptr, WalkB, WalkC};
	TSet<UAnimSequenceBase*> Seen;
	for (int32 Attempt = 0; Attempt < 256; ++Attempt)
	{
		Walker->SetActive(true);
		UAnimSequenceBase* Picked = Walker->GetActiveMoveAnimation();
		TestTrue(TEXT("A candidate is picked on activation"), Picked == WalkA || Picked == WalkB || Picked == WalkC);
		Seen.Add(Picked);

		// 걷는 동안에는 바뀌지 않는다.
		Walker->SetWalkSpeed(300.f);
		TestEqual(TEXT("The walk animation is stable during the activation"), Walker->GetActiveMoveAnimation(), Picked);
		Walker->SetActive(false);
	}
	TestEqual(TEXT("Every candidate is used"), Seen.Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientCrowdWaypointTest,
	"Metropia.Cooking.AmbientCrowd.NavCrowd.WaypointsFollowSplinePointsInTravelOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientCrowdWaypointTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientCrowdActor* Crowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 2);
	Crowd->WalkPath->SetSplinePoints(
		{FVector::ZeroVector, FVector(500.f, 0.f, 0.f), FVector(MetropiaAmbientCrowdTests::PathLength, 0.f, 0.f)},
		ESplineCoordinateSpace::Local);

	TestEqual(TEXT("Waypoint count follows the spline points"), Crowd->GetWaypointCount(), 3);

	const float Tolerance = MetropiaAmbientCrowdTests::Tolerance;
	TestTrue(TEXT("Forward travel starts at the first spline point"),
		Crowd->GetWaypointLocation(0, false, 0.f).Equals(FVector::ZeroVector, Tolerance));
	TestTrue(TEXT("Forward travel visits the middle point second"),
		Crowd->GetWaypointLocation(1, false, 0.f).Equals(FVector(500.f, 0.f, 0.f), Tolerance));
	TestTrue(TEXT("Forward travel ends at the last spline point"),
		Crowd->GetWaypointLocation(2, false, 0.f).Equals(FVector(MetropiaAmbientCrowdTests::PathLength, 0.f, 0.f), Tolerance));
	TestTrue(TEXT("Reverse travel starts at the last spline point"),
		Crowd->GetWaypointLocation(0, true, 0.f).Equals(FVector(MetropiaAmbientCrowdTests::PathLength, 0.f, 0.f), Tolerance));
	TestTrue(TEXT("Reverse travel ends at the first spline point"),
		Crowd->GetWaypointLocation(2, true, 0.f).Equals(FVector::ZeroVector, Tolerance));
	TestTrue(TEXT("Out of range indices clamp to the last waypoint"),
		Crowd->GetWaypointLocation(99, false, 0.f).Equals(FVector(MetropiaAmbientCrowdTests::PathLength, 0.f, 0.f), Tolerance));

	TestTrue(TEXT("Positive offset is on the right of a forward walker"),
		FMath::IsNearlyEqual(Crowd->GetWaypointLocation(1, false, 50.f).Y, 50.0, 1.0));
	TestTrue(TEXT("Positive offset is on the right of a reverse walker"),
		FMath::IsNearlyEqual(Crowd->GetWaypointLocation(1, true, 50.f).Y, -50.0, 1.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientWalkerAgentDefaultsTest,
	"Metropia.Cooking.AmbientCrowd.NavCrowd.WalkerUsesCrowdFollowingAndIgnoresPawnsAndCursor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientWalkerAgentDefaultsTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientWalkerActor* Walker = TestWorld.World->SpawnActor<AMetropiaAmbientWalkerActor>();
	if (!TestNotNull(TEXT("Walker spawns"), Walker))
	{
		return false;
	}

	AMetropiaAmbientAgentController* Controller = Cast<AMetropiaAmbientAgentController>(Walker->GetController());
	if (TestNotNull(TEXT("Spawned walker is possessed by the ambient agent controller"), Controller))
	{
		TestNotNull(TEXT("Controller follows paths with Detour Crowd"),
			Cast<UCrowdFollowingComponent>(Controller->GetPathFollowingComponent()));
	}

	const UCapsuleComponent* Capsule = Walker->GetCapsuleComponent();
	TestEqual(TEXT("Walker ignores other pawns so it never pushes the player or customers"),
		Capsule->GetCollisionResponseToChannel(ECC_Pawn), ECR_Ignore);
	TestEqual(TEXT("Walker ignores cursor traces"), Capsule->GetCollisionResponseToChannel(ECC_Visibility), ECR_Ignore);
	TestEqual(TEXT("Walker still collides with static world geometry"),
		Capsule->GetCollisionResponseToChannel(ECC_WorldStatic), ECR_Block);
	TestFalse(TEXT("RVO is off because it cannot be combined with Detour Crowd"),
		Walker->GetCharacterMovement()->bUseRVOAvoidance);
	TestTrue(TEXT("The convenience mesh variable points at the character mesh"), Walker->WalkerMesh == Walker->GetMesh());

	Walker->SetWalkSpeed(135.f);
	TestTrue(TEXT("Walk speed is applied to the movement component"),
		FMath::IsNearlyEqual(Walker->GetCharacterMovement()->MaxWalkSpeed, 135.f, 0.01f));

	// Crowd 모드를 켜면 충돌이 살아나고, 끄면 다시 충돌 없이 CharacterMovement가 멈춘다.
	Walker->SetNavDriven(true);
	TestTrue(TEXT("Nav driven walker is flagged"), Walker->IsNavDriven());
	TestTrue(TEXT("Nav driven walker collides with the world"), Walker->GetActorEnableCollision());
	TestEqual(TEXT("Nav driven walker walks"), Walker->GetCharacterMovement()->MovementMode, MOVE_Walking);

	Walker->SetNavDriven(false);
	TestFalse(TEXT("Released walker is not flagged"), Walker->IsNavDriven());
	TestFalse(TEXT("Released walker has no collision"), Walker->GetActorEnableCollision());
	TestEqual(TEXT("Released walker no longer moves on its own"), Walker->GetCharacterMovement()->MovementMode, MOVE_None);

	// 풀에 돌려보낼 때(SetActive(false))도 Crowd 모드가 함께 꺼진다.
	Walker->SetNavDriven(true);
	Walker->SetActive(false);
	TestFalse(TEXT("Deactivating a walker also releases nav control"), Walker->IsNavDriven());

	// 발 기준으로 놓으면 캡슐 중심이 반높이만큼 올라간다.
	Walker->PlaceAtFeet(FVector(100.f, 200.f, 0.f), FRotator::ZeroRotator);
	TestTrue(TEXT("PlaceAtFeet puts the feet at the requested location"),
		Walker->GetActorLocation().Equals(FVector(100.f, 200.f, Walker->GetFootOffsetZ()), MetropiaAmbientCrowdTests::Tolerance));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientCrowdNavFallbackTest,
	"Metropia.Cooking.AmbientCrowd.NavCrowd.FallsBackToSplineMovementWithoutNavmesh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientCrowdNavFallbackTest::RunTest(const FString& Parameters)
{
	// 테스트 월드에는 네비메시가 없으므로 이동 요청이 실패하고 스플라인 이동으로 대신해야 한다.
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientCrowdActor* Crowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 8);
	Crowd->bUseNavCrowd = true;

	AMetropiaAmbientWalkerActor* Walker = Crowd->SpawnWalker();
	if (!TestNotNull(TEXT("Walker still spawns when nav crowd is unavailable"), Walker))
	{
		return false;
	}

	TestEqual(TEXT("One walker is active"), Crowd->GetActiveWalkerCount(), 1);
	TestFalse(TEXT("The walker is not nav driven"), Walker->IsNavDriven());
	TestFalse(TEXT("The walker state is not nav driven"), Crowd->ActiveWalkers[0].bNavDriven);
	TestEqual(TEXT("The failed request is counted"), Crowd->ConsecutiveNavFailures, 1);

	Crowd->AdvanceWalkers(1.f);
	TestTrue(TEXT("The fallback walker follows the spline"),
		Walker->GetActorLocation().Equals(MetropiaAmbientCrowdTests::AtFeet(FVector(500.f, 0.f, 0.f)),
			MetropiaAmbientCrowdTests::Tolerance));

	// 연달아 실패하면 이번 실행에서는 더 이상 Crowd 이동을 시도하지 않는다.
	for (int32 Attempt = 0; Attempt < AMetropiaAmbientCrowdActor::MaxConsecutiveNavFailures; ++Attempt)
	{
		Crowd->SpawnWalker();
	}
	TestEqual(TEXT("Failures stop counting once nav crowd is given up"),
		Crowd->ConsecutiveNavFailures, AMetropiaAmbientCrowdActor::MaxConsecutiveNavFailures);
	TestTrue(TEXT("Walkers keep spawning in fallback mode"), Crowd->GetActiveWalkerCount() >= 2);

	// 다시 시작하면 처음부터 다시 시도한다.
	Crowd->StopCrowd();
	Crowd->StartCrowd();
	TestEqual(TEXT("Restarting the crowd resets the failure count to the first attempt"), Crowd->ConsecutiveNavFailures, 1);
	Crowd->StopCrowd();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientCrowdNavLegTest,
	"Metropia.Cooking.AmbientCrowd.NavCrowd.LegsAdvanceAndReleaseTheWalker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientCrowdNavLegTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;

	// 워커가 이미 Crowd 에이전트로 걷고 있는 상태를 직접 만든다. 이동 요청 없이 구간 알림만 흉내 낸다.
	auto MakeNavDriven = [](AMetropiaAmbientCrowdActor* Crowd)
	{
		AMetropiaAmbientWalkerActor* Walker = Crowd->SpawnWalker();
		if (Walker)
		{
			FMetropiaAmbientWalkerState& State = Crowd->ActiveWalkers[0];
			State.bNavDriven = true;
			State.NextWaypoint = 1;
			Walker->SetNavDriven(true);
		}
		return Walker;
	};

	// 1. 마지막 구간이 끝나면 Crowd 모드가 꺼지고 풀로 돌아간다.
	AMetropiaAmbientCrowdActor* Crowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 2);
	AMetropiaAmbientWalkerActor* Walker = MakeNavDriven(Crowd);
	if (!TestNotNull(TEXT("Walker spawns"), Walker))
	{
		return false;
	}

	TestTrue(TEXT("Walker is nav driven"), Walker->IsNavDriven());
	Walker->SetActorLocation(FVector(300.f, 0.f, Walker->GetFootOffsetZ()));

	// 2점 경로라 첫 구간이 곧 마지막 구간이다.
	Crowd->HandleWalkerLegFinished(Walker, true);
	TestEqual(TEXT("Walker leaves the active list after the last leg"), Crowd->GetActiveWalkerCount(), 0);
	TestEqual(TEXT("Walker waits in the pool"), Crowd->PooledWalkers.Num(), 1);
	TestFalse(TEXT("Pooled walker is no longer nav driven"), Walker->IsNavDriven());
	TestFalse(TEXT("Pooled walker is inactive"), Walker->IsActive());
	TestTrue(TEXT("Pooled walker is hidden"), Walker->IsHidden());
	TestFalse(TEXT("Pooled walker has no collision"), Walker->GetActorEnableCollision());

	// 늦게 온 알림은 무시한다.
	Crowd->HandleWalkerLegFinished(Walker, true);
	TestEqual(TEXT("A late notification does nothing"), Crowd->PooledWalkers.Num(), 1);

	// 2. 풀의 워커는 다시 꺼내 쓸 수 있다.
	AMetropiaAmbientWalkerActor* Reused = Crowd->SpawnWalker();
	TestTrue(TEXT("The pooled walker is reused instead of creating a new one"), Reused == Walker);
	TestEqual(TEXT("The reused walker is walking again"), Crowd->GetActiveWalkerCount(), 1);
	Crowd->StopCrowd();

	// 3. 구간 이동이 계속 실패하면 한도 안에서 다시 요청하다가 풀로 돌려보낸다.
	AMetropiaAmbientCrowdActor* FailingCrowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 2);
	AMetropiaAmbientWalkerActor* FailingWalker = MakeNavDriven(FailingCrowd);
	if (TestNotNull(TEXT("Failing walker spawns"), FailingWalker))
	{
		for (int32 Attempt = 0; Attempt <= AMetropiaAmbientCrowdActor::MaxLegRetries + 1 && FailingCrowd->GetActiveWalkerCount() > 0; ++Attempt)
		{
			FailingCrowd->HandleWalkerLegFinished(FailingWalker, false);
		}
		TestEqual(TEXT("Repeated leg failures return the walker to the pool"), FailingCrowd->GetActiveWalkerCount(), 0);
		TestEqual(TEXT("The failed walker is pooled for reuse"), FailingCrowd->PooledWalkers.Num(), 1);
		TestFalse(TEXT("The failed walker is no longer nav driven"), FailingWalker->IsNavDriven());
	}

	// 4. StopCrowd는 Crowd로 걷던 워커의 Crowd 모드도 끄고 풀에 돌려보낸다.
	AMetropiaAmbientCrowdActor* StoppedCrowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 2);
	AMetropiaAmbientWalkerActor* StoppedWalker = MakeNavDriven(StoppedCrowd);
	if (TestNotNull(TEXT("Stopped walker spawns"), StoppedWalker))
	{
		StoppedCrowd->StopCrowd();
		TestFalse(TEXT("StopCrowd releases nav control"), StoppedWalker->IsNavDriven());
		TestEqual(TEXT("StopCrowd empties the active list"), StoppedCrowd->GetActiveWalkerCount(), 0);
	}

	// 5. 스플라인 이동 중인 워커에는 늦은 구간 알림이 영향을 주지 않는다.
	AMetropiaAmbientCrowdActor* ScriptedCrowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 2);
	AMetropiaAmbientWalkerActor* ScriptedWalker = ScriptedCrowd->SpawnWalker();
	if (TestNotNull(TEXT("Scripted walker spawns"), ScriptedWalker))
	{
		ScriptedCrowd->HandleWalkerLegFinished(ScriptedWalker, true);
		TestEqual(TEXT("A leg notification for a spline walker is ignored"), ScriptedCrowd->GetActiveWalkerCount(), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientWalkerStaleMeshTest,
	"Metropia.Cooking.AmbientCrowd.Walker.BodyMeshVariableIsRebindToTheCharacterMesh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientWalkerStaleMeshTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	AMetropiaAmbientWalkerActor* Walker = TestWorld.World->SpawnActor<AMetropiaAmbientWalkerActor>();
	if (!TestNotNull(TEXT("Walker spawns"), Walker))
	{
		return false;
	}

	TestTrue(TEXT("The body mesh variable points at the character mesh after spawning"), Walker->WalkerMesh == Walker->GetMesh());

	// 부모 변경 전에 저장된 BP처럼 WalkerMesh가 빈 컴포넌트를 가리키는 상태를 만든다.
	USkeletalMeshComponent* StaleMesh = NewObject<USkeletalMeshComponent>(Walker, TEXT("StaleWalkerMesh"));
	Walker->WalkerMesh = StaleMesh;
	TestFalse(TEXT("The stale variable no longer points at the character mesh"), Walker->WalkerMesh == Walker->GetMesh());

	Walker->RebindBodyMesh();
	TestTrue(TEXT("Rebinding points the variable at the character mesh again"), Walker->WalkerMesh == Walker->GetMesh());
	TestTrue(TEXT("The accessor used by tests and code also returns the character mesh"), Walker->GetWalkerMesh() == Walker->GetMesh());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAmbientCrowdBusinessTest,
	"Metropia.Cooking.AmbientCrowd.Business.FollowsRoundAndDrainsNaturally",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAmbientCrowdBusinessTest::RunTest(const FString& Parameters)
{
	MetropiaAmbientCrowdTests::FScopedWorld TestWorld;
	TestWorld.World->InitializeActorsForPlay(FURL());
	AMetropiaCookingCustomerSpawner* Spawner = TestWorld.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	++GFrameCounter;
	TestWorld.World->GetTimerManager().Tick(0.f);
	Spawner->SpawnDuration = 1.f;
	Spawner->SpawnStopRemainingSeconds = 0.5f;
	Spawner->bSpawnFirstCustomerImmediately = false;

	AMetropiaAmbientCrowdActor* Crowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 8);
	Crowd->bAutoStart = false;
	Crowd->CustomerSpawner = Spawner;
	Crowd->DispatchBeginPlay();
	TestEqual(TEXT("Before business the closed limit is applied"), Crowd->MaxWalkers, 2);
	TestFalse(TEXT("Binding does not override manual crowd startup"), Crowd->bRunning);
	Crowd->SpawnWalker();
	Crowd->SpawnWalker();
	TestNull(TEXT("Closed crowd refuses a third walker"), Crowd->SpawnWalker());

	Spawner->StartSpawning();
	TestEqual(TEXT("Actual round start raises the limit"), Crowd->MaxWalkers, 5);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		TestNotNull(TEXT("Open crowd can add a walker up to five"), Crowd->SpawnWalker());
	}
	TestNull(TEXT("Open crowd refuses a sixth walker"), Crowd->SpawnWalker());

	// 이미 영업이 시작된 뒤 생성된 군중도 현재 상태를 읽어 동기화한다.
	AMetropiaAmbientCrowdActor* LateCrowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 8);
	LateCrowd->bAutoStart = false;
	LateCrowd->CustomerSpawner = Spawner;
	LateCrowd->DispatchBeginPlay();
	TestEqual(TEXT("Late binding reads the running round"), LateCrowd->MaxWalkers, 5);

	++GFrameCounter;
	TestWorld.World->GetTimerManager().Tick(0.6f);
	TestTrue(TEXT("Round remains active after customer intake stops"), Spawner->IsRoundActive());
	TestEqual(TEXT("Intake stop does not reduce the crowd limit"), Crowd->MaxWalkers, 5);
	++GFrameCounter;
	TestWorld.World->GetTimerManager().Tick(0.5f);
	TestFalse(TEXT("Deadline ends the actual round"), Spawner->IsRoundActive());
	TestEqual(TEXT("Actual round end lowers the limit"), Crowd->MaxWalkers, 2);
	TestEqual(TEXT("Late subscriber also receives round end"), LateCrowd->MaxWalkers, 2);
	TestEqual(TEXT("Closing keeps all five existing walkers visible"), Crowd->GetActiveWalkerCount(), 5);
	TestNull(TEXT("No replacement spawns while above the closed limit"), Crowd->SpawnWalker());

	// 먼저 도착할 세 명만 경로 끝으로 옮겨 자연 퇴장 후 한도를 검증한다.
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Crowd->ActiveWalkers[Index].Progress = MetropiaAmbientCrowdTests::PathLength - 1.f;
	}
	Crowd->AdvanceWalkers(0.01f);
	TestEqual(TEXT("Three arrivals naturally leave two active walkers"), Crowd->GetActiveWalkerCount(), 2);
	TestEqual(TEXT("Departed walkers remain pooled"), Crowd->PooledWalkers.Num(), 3);
	TestNull(TEXT("Closed limit still applies after draining"), Crowd->SpawnWalker());
	Crowd->ReturnToPool(0);
	TestNotNull(TEXT("A vacancy below two is refilled from the pool"), Crowd->SpawnWalker());
	TestEqual(TEXT("Refill restores the closed cap"), Crowd->GetActiveWalkerCount(), 2);

	// 영업이 끝난 방문은 다시 장사할 수 없으므로 새 게임 초기화로 잠금을 풀고 다음 라운드를 시작한다.
	Spawner->ProcessEvent(Spawner->FindFunctionChecked(TEXT("HandleProgressReset")), nullptr);
	Spawner->StartSpawning();
	TestEqual(TEXT("Next round raises the limit again"), Crowd->MaxWalkers, 5);
	Crowd->Destroy();
	TestFalse(TEXT("EndPlay removes the start subscription"),
		Spawner->OnCustomerSpawnStartSignature.IsAlreadyBound(Crowd, &AMetropiaAmbientCrowdActor::HandleBusinessStarted));
	TestFalse(TEXT("EndPlay removes the end subscription"),
		Spawner->OnCustomerSpawnEndSignature.IsAlreadyBound(Crowd, &AMetropiaAmbientCrowdActor::HandleBusinessEnded));

	AMetropiaAmbientCrowdActor* UnboundCrowd = MetropiaAmbientCrowdTests::SpawnCrowd(TestWorld.World, 7);
	UnboundCrowd->bAutoStart = false;
	UnboundCrowd->DispatchBeginPlay();
	TestEqual(TEXT("Without a spawner the existing limit is preserved"), UnboundCrowd->MaxWalkers, 7);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
