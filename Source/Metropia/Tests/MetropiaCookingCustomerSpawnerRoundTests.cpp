#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/BlockingVolume.h"
#include "Components/BrushComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/Character.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Actor/Cooking/MetropiaCookingShutterActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Metropia/UI/Cooking/MetropiaCookingResultWidget.h"
#include "TimerManager.h"

// 라운드 상태와 실제 종료 타이머를 검증하기 위해 이 테스트에서만 비공개 멤버에 접근한다.
#define private public
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#undef private

namespace MetropiaCookingCustomerSpawnerRoundTests
{
struct FScopedRound
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	AMetropiaCookingCustomerSpawner* Spawner = nullptr;
	APlayerController* PlayerController = nullptr;

	FScopedRound()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		Spawner = World->SpawnActor<AMetropiaCookingCustomerSpawner>();
		PlayerController = World->SpawnActor<APlayerController>();
		PlayerController->SetAsLocalPlayerController();
		ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
		LocalPlayer->PlayerController = PlayerController;
		PlayerController->Player = LocalPlayer;
		World->AddController(PlayerController);
		Spawner->ResultWidgetClass = UMetropiaCookingResultWidget::StaticClass();
		Spawner->SpawnDuration = 0.1f;
		Advance(0.0f);
	}

	~FScopedRound()
	{
		if (IsValid(Spawner->ResultWidget))
		{
			Spawner->ResultWidget->RemoveFromParent();
		}
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	void Advance(float Seconds)
	{
		// 같은 프레임의 연속 틱도 처리되도록 프레임 번호를 진행한다.
		++GFrameCounter;
		World->GetTimerManager().Tick(Seconds);
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerRoundLockTest,
	"Metropia.Cooking.CustomerSpawner.RejectsDuplicateStartUntilDeadline",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerRoundLockTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	TestTrue(TEXT("Initial interaction starts the round"),
		Fixture.Spawner->TryWorldInteract_Implementation(Fixture.PlayerController));
	// 설정된 수용 인원이 0명이므로 손님 생성만 중단되고 라운드 시간은 계속 흐른다.
	TestFalse(TEXT("Customer spawning pauses at capacity"), Fixture.Spawner->bSpawningActive);
	TestTrue(TEXT("Round remains active at capacity"), Fixture.Spawner->bRoundActive);
	Fixture.Spawner->RoundSpawnCount = 7;
	Fixture.Advance(0.05f);
	const float Remaining = Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnEndTimer);
	TestFalse(TEXT("Repeated interaction is rejected during the round"),
		Fixture.Spawner->TryWorldInteract_Implementation(Fixture.PlayerController));
	Fixture.Spawner->StartSpawning();
	TestEqual(TEXT("Direct duplicate start preserves round counters"), Fixture.Spawner->RoundSpawnCount, 7);
	TestEqual(TEXT("Duplicate starts do not reset the deadline"),
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnEndTimer), Remaining);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerImmediateResultTest,
	"Metropia.Cooking.CustomerSpawner.ShowsResultAtDeadlineWithRemainingCustomers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerImmediateResultTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	Fixture.Spawner->StartSpawning();
	AMetropiaCookingCustomerCharacter* Customer =
		Fixture.World->SpawnActor<AMetropiaCookingCustomerCharacter>();
	Fixture.Spawner->SpawnedCustomers.Add(Customer);
	Fixture.Spawner->RoundSpawnCount = 1;
	Fixture.Spawner->LastWaitLineIndex = 1;
	Fixture.Advance(0.05f);
	TestNull(TEXT("Result stays hidden before the deadline"), Fixture.Spawner->ResultWidget.Get());
	Fixture.Advance(0.06f);
	TestNotNull(TEXT("Result is created at the deadline without waiting for departure"),
		Fixture.Spawner->ResultWidget.Get());
	TestFalse(TEXT("Round ends at the deadline"), Fixture.Spawner->bRoundActive);
	TestFalse(TEXT("Spawning ends at the deadline"), Fixture.Spawner->bSpawningActive);
	TestTrue(TEXT("Remaining customer is destroyed at the deadline"), Customer->IsActorBeingDestroyed());
	TestTrue(TEXT("Round customer list is cleared"), Fixture.Spawner->SpawnedCustomers.IsEmpty());
	TestEqual(TEXT("Wait line index is reset"), Fixture.Spawner->LastWaitLineIndex, 0);
	// 비공개 UFUNCTION은 리플렉션으로 호출해 늦게 도착한 퇴장 알림을 재현한다.
	struct FDepartureParameters
	{
		AMetropiaCookingCustomerCharacter* Character;
	} DepartureParameters{Customer};
	Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("OnCustomerDestroyed")),
		&DepartureParameters);
	TestFalse(TEXT("Late departure cannot restart spawning"), Fixture.Spawner->bSpawningActive);
	TestFalse(TEXT("No spawn timer remains after the deadline"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerZeroDurationTest,
	"Metropia.Cooking.CustomerSpawner.ZeroDurationShowsResultImmediately",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerZeroDurationTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	Fixture.Spawner->SpawnDuration = 0.0f;
	TestTrue(TEXT("Zero-duration round accepts the initial interaction"),
		Fixture.Spawner->TryWorldInteract_Implementation(Fixture.PlayerController));
	TestNotNull(TEXT("Zero-duration round creates the result synchronously"),
		Fixture.Spawner->ResultWidget.Get());
	TestFalse(TEXT("Zero-duration round is already finished"), Fixture.Spawner->bRoundActive);
	TestFalse(TEXT("Zero-duration round does not leave an end timer"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnEndTimer));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerRoundBlockingTest,
	"Metropia.Cooking.CustomerSpawner.RoundBlockingFollowsBusinessStateAndRestarts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerRoundBlockingTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	ABlockingVolume* Volume = Fixture.World->SpawnActor<ABlockingVolume>();
	Fixture.Spawner->RoundBlockingVolume = Volume;
	const FName OriginalProfile = Volume->GetBrushComponent()->GetCollisionProfileName();
	Fixture.World->InitializeActorsForPlay(FURL());
	Fixture.Spawner->DispatchBeginPlay();
	TestFalse(TEXT("Blocking is disabled before business starts"), Volume->GetActorEnableCollision());
	Fixture.Spawner->StartSpawning();
	TestTrue(TEXT("Business start enables blocking"), Volume->GetActorEnableCollision());
	TestFalse(TEXT("Spawning pauses at zero capacity"), Fixture.Spawner->bSpawningActive);
	TestTrue(TEXT("Capacity pause preserves blocking"), Volume->GetActorEnableCollision());
	Fixture.Spawner->StopSpawning();
	TestTrue(TEXT("Explicit spawn pause preserves blocking"), Volume->GetActorEnableCollision());
	Fixture.Advance(0.11f);
	TestFalse(TEXT("Business deadline disables blocking"), Volume->GetActorEnableCollision());
	TestNotNull(TEXT("Results are shown at the same deadline"), Fixture.Spawner->ResultWidget.Get());
	Fixture.Spawner->ResultWidget->RemoveFromParent();
	// 영업이 끝난 방문은 다시 장사할 수 없으므로 새 방문을 흉내 낸다.
	Fixture.Spawner->bCookingEndedThisVisit = false;
	Fixture.Spawner->StartSpawning();
	TestTrue(TEXT("Next business round enables blocking again"), Volume->GetActorEnableCollision());
	TestEqual(TEXT("Collision profile is preserved"), Volume->GetBrushComponent()->GetCollisionProfileName(), OriginalProfile);
	Fixture.Spawner->Destroy();
	TestFalse(TEXT("Destroying the active spawner releases its blocker"), Volume->GetActorEnableCollision());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerZeroDurationBlockingTest,
	"Metropia.Cooking.CustomerSpawner.ZeroDurationReleasesBlockingAndDestroyedReferenceIsSafe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerZeroDurationBlockingTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	ABlockingVolume* Volume = Fixture.World->SpawnActor<ABlockingVolume>();
	Fixture.Spawner->RoundBlockingVolume = Volume;
	Fixture.Spawner->DispatchBeginPlay();
	Fixture.Spawner->SpawnDuration = 0.0f;
	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Zero-duration business releases blocking immediately"), Volume->GetActorEnableCollision());
	TestFalse(TEXT("Zero-duration business has ended"), Fixture.Spawner->bRoundActive);
	Fixture.Spawner->ResultWidget->RemoveFromParent();
	Volume->Destroy();
	Fixture.Spawner->bCookingEndedThisVisit = false;
	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Destroyed volume reference does not prevent business completion"), Fixture.Spawner->bRoundActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerRandomDelayRangeTest,
	"Metropia.Cooking.CustomerSpawner.RandomSpawnDelayStaysInsideConfiguredRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerRandomDelayRangeTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	TestEqual(TEXT("Default minimum delay"), Fixture.Spawner->SpawnDelayMin, 2.0f);
	TestEqual(TEXT("Default maximum delay"), Fixture.Spawner->SpawnDelayMax, 5.0f);
	TestTrue(TEXT("First customer spawns immediately by default"), Fixture.Spawner->bSpawnFirstCustomerImmediately);

	Fixture.Spawner->SpawnDuration = 100.0f;
	Fixture.Spawner->bSpawnFirstCustomerImmediately = false;
	// 퇴장 후 빈자리가 생겨야 하므로 테이블 하나만큼 수용 인원을 만든다.
	Fixture.Spawner->TableActors.Add(Fixture.World->SpawnActor<AMeropiaCookingCustomerTableActor>());
	Fixture.Spawner->StartSpawning();
	AMetropiaCookingCustomerCharacter* Customer = Fixture.World->SpawnActor<AMetropiaCookingCustomerCharacter>();
	struct FDepartureParameters
	{
		AMetropiaCookingCustomerCharacter* Character;
	} DepartureParameters{Customer};

	// 비공개 함수는 #define private public으로 호출하면 링크 오류가 나므로, 퇴장 알림으로 다음 스폰을 예약시키고
	// 걸린 타이머의 남은 시간으로 랜덤 딜레이를 관찰한다.
	const auto SampleScheduledDelay = [&Fixture, &DepartureParameters]()
	{
		Fixture.Spawner->StopSpawning();
		Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("OnCustomerDestroyed")),
			&DepartureParameters);
		return Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnDelayTimerHandle);
	};

	bool bAllInRange = true;
	for (int32 Index = 0; Index < 100; ++Index)
	{
		const float Delay = SampleScheduledDelay();
		bAllInRange &= Delay >= 2.0f && Delay <= 5.0f;
	}
	TestTrue(TEXT("Delay is always inside [Min, Max]"), bAllInRange);

	Fixture.Spawner->SpawnDelayMin = 4.0f;
	Fixture.Spawner->SpawnDelayMax = 1.0f;
	bool bSwappedInRange = true;
	for (int32 Index = 0; Index < 100; ++Index)
	{
		const float Delay = SampleScheduledDelay();
		bSwappedInRange &= Delay >= 1.0f && Delay <= 4.0f;
	}
	TestTrue(TEXT("Reversed Min/Max still yields a delay between the two values"), bSwappedInRange);

	Fixture.Spawner->SpawnDelayMin = 0.0f;
	Fixture.Spawner->SpawnDelayMax = 0.0f;
	const float ZeroRangeDelay = SampleScheduledDelay();
	TestTrue(TEXT("Zero range still registers a timer"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	TestTrue(TEXT("Zero range delay is tiny but not negative"), ZeroRangeDelay >= 0.0f && ZeroRangeDelay < 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerDelayedFirstSpawnTest,
	"Metropia.Cooking.CustomerSpawner.FirstSpawnFollowsImmediateFlag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerDelayedFirstSpawnTest::RunTest(const FString& Parameters)
{
	{
		// 즉시 스폰: 시작과 동시에 스폰을 시도하므로 딜레이 타이머를 걸지 않는다(용량 0이라 일시 중단됨).
		MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
		Fixture.Spawner->SpawnDuration = 100.0f;
		Fixture.Spawner->bSpawnFirstCustomerImmediately = true;
		Fixture.Spawner->StartSpawning();
		TestFalse(TEXT("Immediate start does not wait for a delay timer"),
			Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	}

	{
		// 딜레이 스폰: 시작 시 [Min, Max] 사이의 타이머만 걸고 아직 스폰하지 않는다.
		MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
		Fixture.Spawner->SpawnDuration = 100.0f;
		Fixture.Spawner->bSpawnFirstCustomerImmediately = false;
		Fixture.Spawner->SpawnDelayMin = 2.0f;
		Fixture.Spawner->SpawnDelayMax = 5.0f;
		Fixture.Spawner->StartSpawning();
		TestTrue(TEXT("Delayed start keeps spawning active"), Fixture.Spawner->bSpawningActive);
		TestTrue(TEXT("Delayed start schedules the first spawn"),
			Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
		const float Remaining =
			Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnDelayTimerHandle);
		TestTrue(TEXT("First spawn delay is inside [Min, Max]"), Remaining >= 2.0f && Remaining <= 5.0f);
		TestTrue(TEXT("No customer exists before the delay elapses"), Fixture.Spawner->SpawnedCustomers.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerScheduledSpawnTimingTest,
	"Metropia.Cooking.CustomerSpawner.ScheduledSpawnWaitsForConfiguredDelay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerScheduledSpawnTimingTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	Fixture.Spawner->SpawnDuration = 100.0f;
	Fixture.Spawner->bSpawnFirstCustomerImmediately = false;
	Fixture.Spawner->SpawnDelayMin = 0.5f;
	Fixture.Spawner->SpawnDelayMax = 0.5f;
	Fixture.Spawner->StartSpawning();
	Fixture.Advance(0.4f);
	TestTrue(TEXT("Spawn is still pending before the delay elapses"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	TestTrue(TEXT("Spawning stays active while waiting"), Fixture.Spawner->bSpawningActive);
	Fixture.Advance(0.2f);
	TestFalse(TEXT("Delay timer is consumed once it elapses"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	// 수용 인원이 0이라 스폰 시도가 일시 중단으로 끝난다. 즉 딜레이 경과 시 실제 스폰 시도가 일어났다.
	TestFalse(TEXT("A spawn attempt happens when the delay elapses"), Fixture.Spawner->bSpawningActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerDepartureDelayTest,
	"Metropia.Cooking.CustomerSpawner.DepartureSchedulesDelayedSpawnInsteadOfImmediate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerDepartureDelayTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	Fixture.Spawner->SpawnDuration = 100.0f;
	Fixture.Spawner->bSpawnFirstCustomerImmediately = false;
	Fixture.Spawner->SpawnDelayMin = 2.0f;
	Fixture.Spawner->SpawnDelayMax = 5.0f;
	// 퇴장 후 빈자리가 생겨야 하므로 테이블 하나만큼 수용 인원을 만든다.
	Fixture.Spawner->TableActors.Add(Fixture.World->SpawnActor<AMeropiaCookingCustomerTableActor>());
	Fixture.Spawner->StartSpawning();

	// 가득 차서 스폰이 멈춘 상태를 재현한다.
	Fixture.Spawner->StopSpawning();
	TestFalse(TEXT("Spawning is paused before the departure"), Fixture.Spawner->bSpawningActive);
	TestFalse(TEXT("No pending spawn before the departure"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));

	AMetropiaCookingCustomerCharacter* Customer = Fixture.World->SpawnActor<AMetropiaCookingCustomerCharacter>();
	Fixture.Spawner->SpawnedCustomers.Add(Customer);
	struct FDepartureParameters
	{
		AMetropiaCookingCustomerCharacter* Character;
	} DepartureParameters{Customer};
	Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("OnCustomerDestroyed")),
		&DepartureParameters);

	// 즉시 스폰했다면 CustomerClass가 없어 스폰 시도가 실패하고 스폰이 다시 중단되었을 것이다.
	TestTrue(TEXT("Departure resumes spawning without spawning immediately"), Fixture.Spawner->bSpawningActive);
	TestTrue(TEXT("Departure schedules the next spawn"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	const float Remaining =
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnDelayTimerHandle);
	TestTrue(TEXT("Departure spawn delay is inside [Min, Max]"), Remaining >= 2.0f && Remaining <= 5.0f);

	// 연달아 퇴장해도 이미 걸린 딜레이를 줄이거나 다시 걸지 않는다.
	Fixture.Advance(1.0f);
	const float RemainingAfterAdvance =
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnDelayTimerHandle);
	Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("OnCustomerDestroyed")),
		&DepartureParameters);
	TestEqual(TEXT("A second departure keeps the existing delay timer"),
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnDelayTimerHandle),
		RemainingAfterAdvance);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerEarlyStopTest,
	"Metropia.Cooking.CustomerSpawner.EarlyStopPreservesRoundAndRejectsDepartureRestart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerEarlyStopTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	Fixture.Spawner->SpawnDuration = 10.0f;
	Fixture.Spawner->SpawnStopRemainingSeconds = 3.0f;
	Fixture.Spawner->bSpawnFirstCustomerImmediately = false;
	Fixture.Spawner->SpawnDelayMin = 9.0f;
	Fixture.Spawner->SpawnDelayMax = 9.0f;
	Fixture.Spawner->TableActors.Add(Fixture.World->SpawnActor<AMeropiaCookingCustomerTableActor>());
	Fixture.Spawner->StartSpawning();
	AMetropiaCookingCustomerCharacter* Customer = Fixture.World->SpawnActor<AMetropiaCookingCustomerCharacter>();
	Fixture.Spawner->SpawnedCustomers.Add(Customer);
	Fixture.Advance(6.0f);
	TestTrue(TEXT("Spawning is allowed before Duration minus N"), Fixture.Spawner->bSpawningActive);
	Fixture.Advance(1.01f);
	TestTrue(TEXT("Spawn window expires at Duration minus N"), Fixture.Spawner->bSpawnTimeElapsed);
	TestFalse(TEXT("Early stop disables spawning"), Fixture.Spawner->bSpawningActive);
	TestFalse(TEXT("Early stop cancels the pending spawn"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	TestTrue(TEXT("Business remains active after early stop"), Fixture.Spawner->bRoundActive);
	TestNull(TEXT("Early stop does not show results"), Fixture.Spawner->ResultWidget.Get());
	TestFalse(TEXT("Existing customers remain after early stop"), Customer->IsActorBeingDestroyed());
	TestTrue(TEXT("Business end timer retains its original deadline"), FMath::IsNearlyEqual(
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnEndTimer), 2.99f, 0.01f));

	// 손님 퇴장 알림이 도착해도 마감된 스폰을 다시 시작할 수 없다.
	struct FDepartureParameters
	{
		AMetropiaCookingCustomerCharacter* Character;
	} DepartureParameters{Customer};
	Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("OnCustomerDestroyed")),
		&DepartureParameters);
	TestFalse(TEXT("Departure cannot resume expired spawning"), Fixture.Spawner->bSpawningActive);
	TestFalse(TEXT("Departure cannot schedule another spawn"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	Fixture.Advance(3.0f);
	TestFalse(TEXT("Business ends at the original deadline"), Fixture.Spawner->bRoundActive);
	TestNotNull(TEXT("Results appear at the original deadline"), Fixture.Spawner->ResultWidget.Get());
	TestFalse(TEXT("Business end clears the stop timer"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnStopTimer));

	Fixture.Spawner->ResultWidget->RemoveFromParent();
	Fixture.Spawner->bCookingEndedThisVisit = false;
	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Next round resets the expired state"), Fixture.Spawner->bSpawnTimeElapsed);
	TestTrue(TEXT("Next round schedules spawning again"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerImmediateStopTest,
	"Metropia.Cooking.CustomerSpawner.StopRemainingAtLeastDurationBlocksFirstSpawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerImmediateStopTest::RunTest(const FString& Parameters)
{
	for (const float StopRemaining : {10.0f, 15.0f})
	{
		for (const bool bImmediate : {false, true})
		{
			MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
			Fixture.Spawner->SpawnDuration = 10.0f;
			Fixture.Spawner->SpawnStopRemainingSeconds = StopRemaining;
			Fixture.Spawner->bSpawnFirstCustomerImmediately = bImmediate;
			Fixture.Spawner->StartSpawning();
			TestTrue(TEXT("N at least Duration closes the spawn window immediately"), Fixture.Spawner->bSpawnTimeElapsed);
			TestFalse(TEXT("First spawn is disabled"), Fixture.Spawner->bSpawningActive);
			TestTrue(TEXT("No customer was spawned"), Fixture.Spawner->SpawnedCustomers.IsEmpty());
			TestFalse(TEXT("First spawn has no pending delay"),
				Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
			TestFalse(TEXT("No zero or negative stop timer is registered"),
				Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnStopTimer));
			TestTrue(TEXT("Business continues for its full duration"), Fixture.Spawner->bRoundActive);
			TestNull(TEXT("Immediate spawn stop does not show results"), Fixture.Spawner->ResultWidget.Get());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerStopRemainingDefaultTest,
	"Metropia.Cooking.CustomerSpawner.ZeroOrNegativeStopRemainingPreservesFullSpawnWindow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerStopRemainingDefaultTest::RunTest(const FString& Parameters)
{
	for (const float StopRemaining : {0.0f, -3.0f})
	{
		MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
		TestEqual(TEXT("Default stop remaining preserves existing behavior"), Fixture.Spawner->SpawnStopRemainingSeconds, 0.0f);
		Fixture.Spawner->SpawnDuration = 10.0f;
		Fixture.Spawner->SpawnStopRemainingSeconds = StopRemaining;
		Fixture.Spawner->bSpawnFirstCustomerImmediately = false;
		Fixture.Spawner->SpawnDelayMin = 20.0f;
		Fixture.Spawner->SpawnDelayMax = 20.0f;
		Fixture.Spawner->StartSpawning();
		TestEqual(TEXT("Stop timer uses the full duration for zero or negative N"),
			Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnStopTimer), 10.0f);
		Fixture.Advance(9.0f);
		TestTrue(TEXT("Spawning remains enabled before business ends"), Fixture.Spawner->bSpawningActive);
		Fixture.Advance(1.01f);
		TestFalse(TEXT("Spawning stops at business end"), Fixture.Spawner->bSpawningActive);
		TestFalse(TEXT("Business end clears the stop timer even at the same deadline"),
			Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnStopTimer));
	}
	return true;
}

namespace MetropiaCookingCustomerSpawnerTimingTests
{
// 요리 레벨 방문 횟수를 가진 GameInstance 위에 스포너를 둔다. 월드를 직접 만드는 FScopedRound에는 GameInstance가 없다.
struct FScopedTimingSession
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	UWorld* World = nullptr;
	UMetropiaGameProgressSubsystem* Progress = nullptr;
	AMetropiaCookingCustomerSpawner* Spawner = nullptr;

	FScopedTimingSession()
	{
		GameInstance->InitializeStandalone();
		World = GameInstance->GetWorld();
		Progress = GameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>();
		Spawner = World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	}

	~FScopedTimingSession()
	{
		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerFirstStartTimingTest,
	"Metropia.Cooking.CustomerSpawner.FirstCookingVisitUsesFirstStartTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerFirstStartTimingTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerTimingTests::FScopedTimingSession Fixture;
	TestNotNull(TEXT("Progress subsystem exists"), Fixture.Progress);
	if (!Fixture.Progress)
	{
		return false;
	}

	// 두 방문의 값을 서로 다르게 두고, 첫 시작 값은 지연 스폰으로 둬서 타이머로 관찰한다.
	Fixture.Spawner->FirstStartTiming.SpawnDuration = 30.0f;
	Fixture.Spawner->FirstStartTiming.SpawnDelayMin = 1.5f;
	Fixture.Spawner->FirstStartTiming.SpawnDelayMax = 1.5f;
	Fixture.Spawner->FirstStartTiming.bSpawnFirstCustomerImmediately = false;
	Fixture.Spawner->SpawnDuration = 100.0f;
	Fixture.Spawner->SpawnDelayMin = 4.0f;
	Fixture.Spawner->SpawnDelayMax = 4.0f;
	Fixture.Spawner->bSpawnFirstCustomerImmediately = false;

	Fixture.Progress->RegisterCookingLevelVisit();
	TestTrue(TEXT("Setup is the first cooking visit"), Fixture.Progress->IsFirstCookingLevelVisit());
	Fixture.Spawner->StartSpawning();
	TestEqual(TEXT("First visit uses the first-start business duration"),
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnEndTimer), 30.0f);
	TestTrue(TEXT("First visit delays the first customer"),
		Fixture.World->GetTimerManager().TimerExists(Fixture.Spawner->SpawnDelayTimerHandle));
	TestEqual(TEXT("First visit uses the first-start spawn delay"),
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnDelayTimerHandle), 1.5f);

	// 영업을 끝내고 두 번째 방문의 장사를 시작한다. 비공개 UFUNCTION은 ProcessEvent로 호출해 영업 종료 타이머를 대신한다.
	Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("HandleOnSpawnEnd")), nullptr);
	TestFalse(TEXT("First business round has ended"), Fixture.Spawner->bRoundActive);

	Fixture.Progress->RegisterCookingLevelVisit();
	TestFalse(TEXT("Setup is no longer the first cooking visit"), Fixture.Progress->IsFirstCookingLevelVisit());
	Fixture.Spawner->bCookingEndedThisVisit = false; // 두 번째 방문은 새 스포너이므로 잠금이 없다.
	Fixture.Spawner->StartSpawning();
	TestEqual(TEXT("Later visit uses the regular business duration"),
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnEndTimer), 100.0f);
	TestEqual(TEXT("Later visit uses the regular spawn delay"),
		Fixture.World->GetTimerManager().GetTimerRemaining(Fixture.Spawner->SpawnDelayTimerHandle), 4.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerShutterTest,
	"Metropia.Cooking.CustomerSpawner.ShuttersOpenDuringBusinessAndCloseAfterExit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerShutterTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	AMetropiaCookingShutterActor* First = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	AMetropiaCookingShutterActor* Second = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Fixture.Spawner->ShutterActors.Add(First);
	Fixture.Spawner->ShutterActors.Add(Second);
	// 비어 있는 칸과 파괴된 셔터가 섞여 있어도 나머지 셔터는 전환되어야 한다.
	Fixture.Spawner->ShutterActors.Add(nullptr);
	Fixture.Spawner->ShutterActors.Add(Fixture.World->SpawnActor<AMetropiaCookingShutterActor>());
	Fixture.Spawner->ShutterActors.Last()->Destroy();

	Fixture.Spawner->DispatchBeginPlay();
	TestTrue(TEXT("Shutters are active before business starts"), First->IsShutterActive() && Second->IsShutterActive());

	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Business start deactivates the first shutter"), First->IsShutterActive());
	TestFalse(TEXT("Business start deactivates every shutter"), Second->IsShutterActive());

	Fixture.Advance(0.11f);
	TestFalse(TEXT("Business end alone keeps the shutters open until the result is confirmed"),
		First->IsShutterActive());
	TestNotNull(TEXT("Business end shows the result"), Fixture.Spawner->ResultWidget.Get());
	TestTrue(TEXT("The spawner listens for the result confirmation"),
		Fixture.Spawner->ResultWidget->OnCookingExit.IsBound());

	// 종료 시퀀스가 지정되지 않은 레벨은 확인 버튼 즉시 셔터를 활성화한다.
	Fixture.Spawner->ResultWidget->OnCookingExit.Broadcast(false, 0);
	TestTrue(TEXT("Confirming the result activates the first shutter"), First->IsShutterActive());
	TestTrue(TEXT("Confirming the result activates every shutter"), Second->IsShutterActive());
	TestFalse(TEXT("Missing sequence does not leave the spawner locked"), Fixture.Spawner->bExitSequencePlaying);

	Fixture.Spawner->ResultWidget->RemoveFromParent();
	Fixture.Spawner->bCookingEndedThisVisit = false;
	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Next business round deactivates the shutters again"), First->IsShutterActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerSkipRestrictionShutterTest,
	"Metropia.Cooking.CustomerSpawner.SkipFirstVisitRestrictionStartsWithShuttersInactive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerSkipRestrictionShutterTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Fixture.Spawner->ShutterActors.Add(Shutter);
	Fixture.Spawner->bSkipFirstVisitRestriction = true;

	Fixture.Spawner->DispatchBeginPlay();
	TestFalse(TEXT("Skipping the first visit restriction starts with the shutter inactive"), Shutter->IsShutterActive());

	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Business start keeps the shutter inactive"), Shutter->IsShutterActive());

	// 시작 시에만 비활성화하므로 영업 종료 후에는 정상적으로 활성화된다.
	Fixture.Advance(0.11f);
	Fixture.Spawner->ResultWidget->OnCookingExit.Broadcast(false, 0);
	TestTrue(TEXT("Confirming the result activates the shutter as usual"), Shutter->IsShutterActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerLaterVisitShutterTest,
	"Metropia.Cooking.CustomerSpawner.LaterCookingVisitStartsWithShuttersInactive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerLaterVisitShutterTest::RunTest(const FString& Parameters)
{
	// 첫 방문은 기존처럼 셔터가 켜진 채 시작하고 다음 프레임에 플레이어를 옮긴다.
	{
		MetropiaCookingCustomerSpawnerTimingTests::FScopedTimingSession Fixture;
		if (!TestNotNull(TEXT("Progress subsystem exists"), Fixture.Progress))
		{
			return false;
		}
		AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
		Fixture.Spawner->ShutterActors.Add(Shutter);
		Fixture.Progress->RegisterCookingLevelVisit();

		Fixture.Spawner->DispatchBeginPlay();
		TestTrue(TEXT("The first visit starts with the shutter active"), Shutter->IsShutterActive());
	}

	// 첫 방문이 아니면 셔터가 꺼진 채 시작하고, 영업 후에는 정상적으로 활성화된다.
	{
		MetropiaCookingCustomerSpawnerTimingTests::FScopedTimingSession Fixture;
		if (!TestNotNull(TEXT("Progress subsystem exists"), Fixture.Progress))
		{
			return false;
		}
		AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
		Fixture.Spawner->ShutterActors.Add(Shutter);
		Fixture.Progress->RegisterCookingLevelVisit();
		Fixture.Progress->RegisterCookingLevelVisit();
		TestFalse(TEXT("Setup is not the first cooking visit"), Fixture.Progress->IsFirstCookingLevelVisit());

		Fixture.Spawner->DispatchBeginPlay();
		TestFalse(TEXT("A later visit starts with the shutter inactive"), Shutter->IsShutterActive());

		Fixture.Spawner->ActivateShutters();
		TestTrue(TEXT("Business end activates the shutter as usual"), Shutter->IsShutterActive());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerGameClearPendingTest,
	"Metropia.Cooking.CustomerSpawner.CompletedGameKeepsShuttersInactiveAndInteractionPlaysClearSequence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerGameClearPendingTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerTimingTests::FScopedTimingSession Fixture;
	if (!TestNotNull(TEXT("Progress subsystem exists"), Fixture.Progress))
	{
		return false;
	}
	AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Fixture.Spawner->ShutterActors.Add(Shutter);
	// 첫 방문이면 셔터가 켜진 채 시작하지만, 게임 완료가 확정된 채 들어오면 켜지지 않아야 한다.
	Fixture.Progress->RegisterCookingLevelVisit();
	TestTrue(TEXT("Setup commits the game completion"), Fixture.Progress->TryCompleteGame(0));
	Fixture.Spawner->GuideText = FText::FromString(TEXT("Start business"));
	Fixture.Spawner->GameClearGuideText = FText::FromString(TEXT("Hang the signboard"));
	TestEqual(TEXT("Guide shows the regular text before completion is pending"),
		Fixture.Spawner->GetActiveGuideText().ToString(), TEXT("Start business"));

	Fixture.Spawner->DispatchBeginPlay();
	TestTrue(TEXT("A committed completion is restored as pending"), Fixture.Spawner->IsGameClearPending());
	TestEqual(TEXT("Pending completion shows the signboard guide text"),
		Fixture.Spawner->GetActiveGuideText().ToString(), TEXT("Hang the signboard"));
	TestFalse(TEXT("Pending completion starts with the shutter inactive"), Shutter->IsShutterActive());

	// 완료 대기 중에는 영업을 시작하지 못하고, 상호작용은 완료 연출로 연결된다.
	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Pending completion blocks the business round"), Fixture.Spawner->bRoundActive);
	AActor* Interactor = Fixture.World->SpawnActor<AActor>();
	TestTrue(TEXT("Interaction is accepted while the completion is pending"),
		Fixture.Spawner->TryWorldInteract_Implementation(Interactor));
	TestFalse(TEXT("Interaction does not start a business round"), Fixture.Spawner->bRoundActive);
	// 시퀀스가 지정되지 않았으므로 바로 마무리되어 완료 대기가 해제된다.
	TestFalse(TEXT("Missing sequence finishes the completion immediately"), Fixture.Spawner->IsGameClearPending());
	TestEqual(TEXT("Finished completion restores the regular guide text"),
		Fixture.Spawner->GetActiveGuideText().ToString(), TEXT("Start business"));
	TestFalse(TEXT("Completion sequence never activates the shutter by itself"), Shutter->IsShutterActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerShowGameCompletedWidgetTest,
	"Metropia.Cooking.CustomerSpawner.ShowGameCompletedWidgetIsCallableWithoutResultWidgetOnScreen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerShowGameCompletedWidgetTest::RunTest(const FString& Parameters)
{
	// 시퀀스 이벤트에서 호출하는 함수라 결과창이 화면에 없어도(레벨 재진입 등) 결과 위젯을 만들어 안전하게 동작해야 한다.
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	TestNull(TEXT("Result widget does not exist before the call"), Fixture.Spawner->ResultWidget.Get());
	Fixture.Spawner->ShowGameCompletedWidget();
	TestNotNull(TEXT("The call creates the result widget"), Fixture.Spawner->ResultWidget.Get());
	TestFalse(TEXT("The result widget is not added to the viewport"), Fixture.Spawner->ResultWidget->IsInViewport());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerShutterBeginPlayOrderTest,
	"Metropia.Cooking.CustomerSpawner.ShutterBeginPlayAfterSpawnerKeepsSpawnerDecision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerShutterBeginPlayOrderTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Fixture.Spawner->ShutterActors.Add(Shutter);
	Fixture.Spawner->bSkipFirstVisitRestriction = true;

	// 레벨에서는 스포너의 BeginPlay가 셔터보다 먼저 올 수 있다. 셔터가 뒤늦게 BeginPlay해도 결정이 유지되어야 한다.
	Fixture.Spawner->DispatchBeginPlay();
	TestFalse(TEXT("Spawner turns the shutter off at its BeginPlay"), Shutter->IsShutterActive());
	Shutter->DispatchBeginPlay();
	TestFalse(TEXT("Shutter BeginPlay after the spawner does not turn it back on"), Shutter->IsShutterActive());
	TestTrue(TEXT("The shutter mesh stays hidden"), Shutter->GetShutterMesh()->bHiddenInGame);

	// 반대로 셔터가 먼저 BeginPlay해도 같은 결과여야 한다.
	AMetropiaCookingShutterActor* EarlyShutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Fixture.Spawner->ShutterActors.Add(EarlyShutter);
	EarlyShutter->DispatchBeginPlay();
	Fixture.Spawner->SetShuttersActive(false);
	TestFalse(TEXT("Shutter that began first also follows the spawner"), EarlyShutter->IsShutterActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerShutterTeleportTest,
	"Metropia.Cooking.CustomerSpawner.TeleportsPlayerOnFirstShutterActivationAfterBusiness",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerShutterTeleportTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Fixture.Spawner->ShutterActors.Add(Shutter);
	ATargetPoint* Point = Fixture.World->SpawnActor<ATargetPoint>(FVector(500.0, 200.0, 100.0), FRotator::ZeroRotator);
	Fixture.Spawner->ShutterTeleportPoint = Point;

	ACharacter* Character = Fixture.World->SpawnActor<ACharacter>(FVector(0.0, 0.0, 200.0), FRotator(0.0, 45.0, 0.0));
	Fixture.PlayerController->Possess(Character);
	if (!TestTrue(TEXT("The test player is possessed"), Fixture.PlayerController->GetPawn() == Character))
	{
		return false;
	}
	const FVector Start = Character->GetActorLocation();

	const float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Expected(500.0, 200.0, 100.0 + HalfHeight);

	// 레벨 시작 시 셔터가 활성화되면 BeginPlay 안이 아니라 다음 프레임에 옮긴다.
	Fixture.Spawner->DispatchBeginPlay();
	TestTrue(TEXT("BeginPlay itself does not move the player"), Character->GetActorLocation().Equals(Start, 1.0));
	Fixture.Advance(0.0f);
	TestTrue(TEXT("The player is moved on the next frame after BeginPlay"),
		Character->GetActorLocation().Equals(Expected, 1.0));
	Character->SetActorLocation(Start);

	// 영업 중에 셔터가 비활성화되어도 옮기지 않고, 영업 후 첫 활성화에서 옮긴다.
	Fixture.Spawner->StartSpawning();
	TestTrue(TEXT("Business start does not move the player"), Character->GetActorLocation().Equals(Start, 1.0));
	Fixture.Spawner->ActivateShutters();
	TestTrue(TEXT("First activation after business moves the player to the point"),
		Character->GetActorLocation().Equals(Expected, 1.0));
	TestEqual(TEXT("Teleport keeps the facing"), Character->GetActorRotation().Yaw, 45.0, 0.1);
	TestTrue(TEXT("The shutter is activated"), Shutter->IsShutterActive());

	// 시퀀스 이벤트 뒤에 안전망이 다시 호출되어도 플레이어를 다시 끌어오지 않는다.
	const FVector Moved(-300.0, 0.0, 200.0);
	Character->SetActorLocation(Moved);
	Fixture.Spawner->ActivateShutters();
	TestTrue(TEXT("A repeated activation does not teleport again"), Character->GetActorLocation().Equals(Moved, 1.0));

	// 다음 영업을 마치면 다시 옮긴다.
	Fixture.Spawner->ResultWidget->RemoveFromParent();
	Fixture.Spawner->StartSpawning();
	Fixture.Spawner->ActivateShutters();
	TestTrue(TEXT("The next business teleports the player again"), Character->GetActorLocation().Equals(Expected, 1.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerStartTeleportSkippedTest,
	"Metropia.Cooking.CustomerSpawner.StartTeleportIsSkippedWhenShuttersStartInactiveOrBusinessBegins",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerStartTeleportSkippedTest::RunTest(const FString& Parameters)
{
	// 첫 방문 제한을 건너뛰면 셔터가 꺼진 채 시작하므로 옮기지 않는다.
	{
		MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
		AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
		Fixture.Spawner->ShutterActors.Add(Shutter);
		Fixture.Spawner->ShutterTeleportPoint = Fixture.World->SpawnActor<ATargetPoint>(FVector(500.0, 200.0, 100.0), FRotator::ZeroRotator);
		Fixture.Spawner->bSkipFirstVisitRestriction = true;
		ACharacter* Character = Fixture.World->SpawnActor<ACharacter>(FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator);
		Fixture.PlayerController->Possess(Character);
		const FVector Start = Character->GetActorLocation();

		Fixture.Spawner->DispatchBeginPlay();
		Fixture.Advance(0.0f);
		TestFalse(TEXT("The shutter starts inactive with the skip flag"), Shutter->IsShutterActive());
		TestTrue(TEXT("Skipping the first visit restriction does not move the player"),
			Character->GetActorLocation().Equals(Start, 1.0));
	}

	// BeginPlay와 같은 프레임에 영업이 시작되면 셔터가 꺼져 있으므로 다음 프레임에 옮기지 않는다.
	{
		MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
		AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
		Fixture.Spawner->ShutterActors.Add(Shutter);
		Fixture.Spawner->ShutterTeleportPoint = Fixture.World->SpawnActor<ATargetPoint>(FVector(500.0, 200.0, 100.0), FRotator::ZeroRotator);
		ACharacter* Character = Fixture.World->SpawnActor<ACharacter>(FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator);
		Fixture.PlayerController->Possess(Character);
		const FVector Start = Character->GetActorLocation();

		Fixture.Spawner->DispatchBeginPlay();
		Fixture.Spawner->StartSpawning();
		Fixture.Advance(0.0f);
		TestTrue(TEXT("A business started before the next frame keeps the player in place"),
			Character->GetActorLocation().Equals(Start, 1.0));
		TestFalse(TEXT("The shutter stays inactive during the business"), Shutter->IsShutterActive());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerShutterTeleportNoPointTest,
	"Metropia.Cooking.CustomerSpawner.ShutterActivationWithoutTeleportPointKeepsPlayerInPlace",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerShutterTeleportNoPointTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Fixture.Spawner->ShutterActors.Add(Shutter);
	ACharacter* Character = Fixture.World->SpawnActor<ACharacter>(FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator);
	Fixture.PlayerController->Possess(Character);
	const FVector Start = Character->GetActorLocation();

	Fixture.Spawner->StartSpawning();
	Fixture.Spawner->ActivateShutters();
	TestTrue(TEXT("No teleport point leaves the player in place"), Character->GetActorLocation().Equals(Start, 1.0));
	TestTrue(TEXT("The shutter is still activated"), Shutter->IsShutterActive());
	TestFalse(TEXT("The pending flag is consumed even without a point"), Fixture.Spawner->bShutterTeleportPending);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerExitSequenceLockTest,
	"Metropia.Cooking.CustomerSpawner.ExitSequenceBlocksNewBusinessUntilFinished",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerExitSequenceLockTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Fixture.Spawner->ShutterActors.Add(Shutter);
	Shutter->SetShutterActive(false);

	// 종료 시퀀스가 재생 중인 상태를 재현한다. 결과창이 닫혀 있어도 새 영업은 시작할 수 없다.
	Fixture.Spawner->bExitSequencePlaying = true;
	TestFalse(TEXT("Interaction is rejected during the exit sequence"),
		Fixture.Spawner->TryWorldInteract_Implementation(Fixture.PlayerController));
	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Business cannot start during the exit sequence"), Fixture.Spawner->bRoundActive);

	Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("HandleExitSequenceFinished")), nullptr);
	TestFalse(TEXT("Finishing the sequence releases the lock"), Fixture.Spawner->bExitSequencePlaying);
	TestTrue(TEXT("Finishing the sequence activates the shutters"), Shutter->IsShutterActive());

	Shutter->SetShutterActive(false);
	Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("HandleExitSequenceFinished")), nullptr);
	TestFalse(TEXT("A duplicate finish notification is ignored"), Shutter->IsShutterActive());

	Fixture.Spawner->StartSpawning();
	TestTrue(TEXT("Business can start after the sequence"), Fixture.Spawner->bRoundActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerSpawnerEndedVisitLockTest,
	"Metropia.Cooking.CustomerSpawner.EndedBusinessBlocksRestartUntilNewVisit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerSpawnerEndedVisitLockTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerSpawnerRoundTests::FScopedRound Fixture;
	TestFalse(TEXT("A fresh visit is not locked"), Fixture.Spawner->bCookingEndedThisVisit);
	Fixture.Spawner->StartSpawning();
	TestTrue(TEXT("Business starts on a fresh visit"), Fixture.Spawner->bRoundActive);
	Fixture.Advance(0.11f);
	TestFalse(TEXT("Business has ended"), Fixture.Spawner->bRoundActive);
	TestTrue(TEXT("Ending business locks the visit"), Fixture.Spawner->bCookingEndedThisVisit);

	Fixture.Spawner->ResultWidget->RemoveFromParent();
	TestFalse(TEXT("Interaction cannot restart business"),
		Fixture.Spawner->TryWorldInteract_Implementation(Fixture.PlayerController));
	Fixture.Spawner->StartSpawning();
	TestFalse(TEXT("Direct start cannot restart business"), Fixture.Spawner->bRoundActive);

	// 목표 연출 대기 중에는 같은 상호작용으로 연출을 시작할 수 있어야 한다.
	Fixture.Spawner->bAdditionalGoalPending = true;
	TestTrue(TEXT("Pending goal interaction still works after the business ended"),
		Fixture.Spawner->TryWorldInteract_Implementation(Fixture.PlayerController));
	Fixture.Spawner->bAdditionalGoalPending = false;

	// 새 게임 초기화는 잠금을 푼다.
	Fixture.Spawner->ProcessEvent(Fixture.Spawner->FindFunctionChecked(TEXT("HandleProgressReset")), nullptr);
	TestFalse(TEXT("Progress reset releases the lock"), Fixture.Spawner->bCookingEndedThisVisit);
	Fixture.Spawner->StartSpawning();
	TestTrue(TEXT("Business can start again after a progress reset"), Fixture.Spawner->bRoundActive);
	return true;
}

#endif
