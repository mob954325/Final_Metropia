#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/BlockingVolume.h"
#include "Components/BrushComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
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

#endif
