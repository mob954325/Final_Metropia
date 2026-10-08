#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "BrainComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "Metropia/Enemy/MetropiaEnemyMimicChest.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AIPerceptionTypes.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "BehaviorTree/Composites/BTComposite_Sequence.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Enemy/MetropiaEnemyGhost.h"
#include "UObject/Script.h"

#include "Metropia/Actor/Environment/MetropiaEnemySpawnerActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaExitCallButtonActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaTrainCallButtonActor.h"
#include "Metropia/Actor/Environment/MetropiaTrainArea.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "MovieSceneObjectBindingID.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "Sections/MovieSceneFloatSection.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

struct FMetropiaEnemySpawnerTestWorld
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	UBehaviorTree* Tree = nullptr;
	FDelegateHandle SpawnHandler;
	AMetropiaCharacter* Player = nullptr;
	TArray<TObjectPtr<ATargetPoint>> Points;

	FMetropiaEnemySpawnerTestWorld()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		World->CreateAISystem();
		Player = World->SpawnActor<AMetropiaCharacter>();
		for (int32 Index = 0; Index < 8; ++Index)
		{
			Points.Add(World->SpawnActor<ATargetPoint>(
				FVector(1000.f + Index * 500.f, 0.f, 100.f), FRotator::ZeroRotator));
		}

		// 콘텐츠 에셋 없이 실제 AI 초기화와 소환 성공 경로를 실행한다.
		Tree = NewObject<UBehaviorTree>();
		Tree->BlackboardAsset = NewObject<UBlackboardData>(Tree);
		FBlackboardEntry PlayerEntry;
		PlayerEntry.EntryName = TEXT("Player");
		PlayerEntry.KeyType = NewObject<UBlackboardKeyType_Object>(Tree->BlackboardAsset);
		Tree->BlackboardAsset->Keys.Add(PlayerEntry);
		FBlackboardEntry PositionEntry;
		PositionEntry.EntryName = TEXT("TargetPosition");
		PositionEntry.KeyType = NewObject<UBlackboardKeyType_Vector>(Tree->BlackboardAsset);
		Tree->BlackboardAsset->Keys.Add(PositionEntry);
		FBlackboardEntry DistanceEntry;
		DistanceEntry.EntryName = TEXT("Distance");
		DistanceEntry.KeyType = NewObject<UBlackboardKeyType_Float>(Tree->BlackboardAsset);
		Tree->BlackboardAsset->Keys.Add(DistanceEntry);
		FBlackboardEntry StateEntry;
		StateEntry.EntryName = TEXT("State");
		StateEntry.KeyType = NewObject<UBlackboardKeyType_Enum>(Tree->BlackboardAsset);
		Tree->BlackboardAsset->Keys.Add(StateEntry);
		FBlackboardEntry AwakeEntry;
		AwakeEntry.EntryName = TEXT("IsAwake");
		AwakeEntry.KeyType = NewObject<UBlackboardKeyType_Bool>(Tree->BlackboardAsset);
		Tree->BlackboardAsset->Keys.Add(AwakeEntry);
		Tree->RootNode = NewObject<UBTComposite_Sequence>(Tree);
		FBTCompositeChild Child;
		Child.ChildTask = NewObject<UBTTask_Wait>(Tree);
		Tree->RootNode->Children.Add(Child);
		SpawnHandler = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([this](AActor* Actor)
		{
			if (AMetropiaEnemyAIControllerBase* AI = Cast<AMetropiaEnemyAIControllerBase>(Actor))
			{
				AI->RunBTAsset = Tree;
			}
		}));
	}

	~FMetropiaEnemySpawnerTestWorld()
	{
		World->RemoveOnActorSpawnedHandler(SpawnHandler);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	AMetropiaEnemySpawnerActor* CreateSpawner()
	{
		AMetropiaEnemySpawnerActor* Spawner = World->SpawnActor<AMetropiaEnemySpawnerActor>();
		Spawner->SpawnPoints = Points;
		Spawner->SpawnPerBurst = 2;
		return Spawner;
	}

	void DestroyEnemies(AMetropiaEnemySpawnerActor* Spawner)
	{
		const TSet<TWeakObjectPtr<AMetropiaEnemyCharacterBase>> Enemies = Spawner->LiveEnemies;
		for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : Enemies)
		{
			if (Enemy.IsValid())
			{
				Enemy->Destroy();
			}
		}
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyImmediateChaseTest,
	"Metropia.EnemyAI.ImmediateChaseWithoutSight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyImmediateChaseTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;
	Fixture.Player->SetActorLocation(FVector(100000.f, 0.f, 0.f));
	AMetropiaEnemyCharacterBase* Enemy = Fixture.World->SpawnActor<AMetropiaEnemyCharacterBase>();
	if (!TestNotNull(TEXT("Enemy spawned"), Enemy)) return false;

	Enemy->SpawnDefaultController();
	AMetropiaEnemyAIControllerBase* AI = Cast<AMetropiaEnemyAIControllerBase>(Enemy->GetController());
	if (!TestNotNull(TEXT("Enemy has AI controller"), AI)) return false;
	UBlackboardComponent* Blackboard = AI->GetBlackboardComponent();
	if (!TestNotNull(TEXT("Blackboard initialized on possess"), Blackboard)) return false;

	// 스포너의 별도 타겟 주입 없이 시야 밖 플레이어를 스폰 즉시 추격해야 한다.
	TestTrue(TEXT("Player reference initialized without sight"), Blackboard->GetValueAsObject(AI->GetPlayerKeyName()) == Fixture.Player);
	TestEqual(TEXT("Enemy immediately enters chase"), Enemy->GetState(), EEnemyState::Chase);
	TestEqual(TEXT("Blackboard state starts in chase"), Blackboard->GetValueAsEnum(TEXT("State")), static_cast<uint8>(EEnemyState::Chase));
	TestTrue(TEXT("Target position initialized"), Blackboard->GetValueAsVector(TEXT("TargetPosition")).Equals(Fixture.Player->GetActorLocation()));

	TestEqual(TEXT("Distance initialized"), Blackboard->GetValueAsFloat(TEXT("Distance")), static_cast<float>(FVector::Dist2D(Enemy->GetActorLocation(), Fixture.Player->GetActorLocation())));

	// 감지 실패 이벤트를 직접 호출해도 플레이어 참조가 지워지면 안 된다.
	FAIStimulus LostSight;
	LostSight.Type = UAISense::GetSenseID<UAISense_Sight>();
	AI->ProcessTargetUpdated(Fixture.Player, LostSight);
	TestTrue(TEXT("Lost sight preserves player reference"), Blackboard->GetValueAsObject(AI->GetPlayerKeyName()) == Fixture.Player);
	TestEqual(TEXT("Lost sight preserves chase state"), Enemy->GetState(), EEnemyState::Chase);

	Blackboard->ClearValue(AI->GetPlayerKeyName());
	Enemy->SetState(EEnemyState::Idle);
	AI->ReevaluateSight();
	TestTrue(TEXT("Reevaluation finds player without perception"), Blackboard->GetValueAsObject(AI->GetPlayerKeyName()) == Fixture.Player);
	TestEqual(TEXT("Reevaluation resumes chase"), Enemy->GetState(), EEnemyState::Chase);

	// 플레이어보다 먼저 스폰된 적도 플레이어 생성 후 재시도로 추격해야 한다.
	Fixture.Player->Destroy();
	AMetropiaEnemyCharacterBase* EarlyEnemy = Fixture.World->SpawnActor<AMetropiaEnemyCharacterBase>();
	if (!TestNotNull(TEXT("Enemy spawned before player"), EarlyEnemy)) return false;
	EarlyEnemy->SpawnDefaultController();
	AMetropiaEnemyAIControllerBase* EarlyAI = Cast<AMetropiaEnemyAIControllerBase>(EarlyEnemy->GetController());
	if (!TestNotNull(TEXT("Early enemy has controller"), EarlyAI)) return false;
	Fixture.Player = Fixture.World->SpawnActor<AMetropiaCharacter>();
	// 타이머 등록 프레임과 만료 프레임을 분리해 실제 프레임 진행을 재현한다.
	Fixture.World->GetTimerManager().Tick(0.f);
	++GFrameCounter;
	Fixture.World->GetTimerManager().Tick(0.3f);
	TestTrue(TEXT("Late player reference acquired"), EarlyAI->GetBlackboardComponent()->GetValueAsObject(EarlyAI->GetPlayerKeyName()) == Fixture.Player);
	TestEqual(TEXT("Late player starts chase"), EarlyEnemy->GetState(), EEnemyState::Chase);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemySpawnerAllClassesTest,
	"Metropia.EnemySpawner.AllClassesRespectsCountsCapacityAndRetries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemySpawnerAllClassesTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;
	TestNotNull(TEXT("World has AI system"), Fixture.World->GetAISystem());
	AMetropiaEnemyAIControllerBase* Probe = Fixture.World->SpawnActor<AMetropiaEnemyAIControllerBase>();
	TestTrue(TEXT("AI controller receives test behavior tree"), Probe->RunBTAsset == Fixture.Tree);
	TestTrue(TEXT("Test behavior tree can run"), Probe->RunBehaviorTreeAsset());
	TestNotNull(TEXT("Test AI initializes blackboard"), Probe->GetBlackboardComponent());
	Probe->Destroy();
	AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
	Spawner->ClassSelection = EMetropiaSpawnClassSelection::All;
	Spawner->EnemyClasses = { AMetropiaEnemyCharacterBase::StaticClass(), AMetropiaEnemyGhost::StaticClass(), nullptr, AMetropiaEnemyCharacterBase::StaticClass() };
	Spawner->EnemySpawnCounts = { 2, 5, 99, 0 };
	Spawner->SpawnCountPerClass = 3;
	Spawner->TotalSpawnCount = 1;
	Spawner->MaxAliveCount = 2;
	Spawner->SpawnPoints = { nullptr };
	Spawner->ActivateSpawner(Fixture.Player);
	TestEqual(TEXT("Total is the sum of counts for valid registered entries"), Spawner->PlannedCount, 7);

	Spawner->SpawnBurst();
	TestEqual(TEXT("Failed spawn locations do not consume quotas"), Spawner->GetSpawnedCount(), 0);
	TestEqual(TEXT("Failed burst is retried"), Spawner->FailedBurstCount, 1);
	Spawner->SpawnPoints = Fixture.Points;
	Spawner->EnemyClasses = { AMetropiaEnemyCharacterBase::StaticClass() };
	Spawner->EnemySpawnCounts = { 50 };

	TMap<UClass*, int32> Counts;
	for (int32 Burst = 0; Burst < 8 && Spawner->GetSpawnerState() == EMetropiaSpawnerState::Active; ++Burst)
	{
		const int32 PreviousCount = Spawner->GetSpawnedCount();
		Spawner->SpawnBurst();
		TestTrue(TEXT("Burst produces at least one enemy"), Spawner->GetSpawnedCount() > PreviousCount);
		TestTrue(TEXT("Alive count respects capacity"), Spawner->GetAliveCount() <= 2);
		for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : Spawner->LiveEnemies)
		{
			if (Enemy.IsValid())
			{
				++Counts.FindOrAdd(Enemy->GetClass());
				TestEqual(TEXT("Spawned enemy is chasing the player"), Enemy->GetState(), EEnemyState::Chase);
			}
		}
		Fixture.DestroyEnemies(Spawner);
	}
	TestEqual(TEXT("Base class quota fulfilled"), Counts.FindRef(AMetropiaEnemyCharacterBase::StaticClass()), 2);
	TestEqual(TEXT("Ghost quota survives registration edits"), Counts.FindRef(AMetropiaEnemyGhost::StaticClass()), 5);
	TestEqual(TEXT("Exactly seven enemies spawned"), Spawner->GetSpawnedCount(), 7);
	TestEqual(TEXT("Wave clears after all quotas and deaths"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Cleared);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemySpawnerAllLegacyTest,
	"Metropia.EnemySpawner.AllClassesSupportsLegacyClass",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemySpawnerAllLegacyTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;
	AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
	Spawner->ClassSelection = EMetropiaSpawnClassSelection::All;
	Spawner->EnemyClass = AMetropiaEnemyCharacterBase::StaticClass();
	Spawner->SpawnCountPerClass = 2;
	Spawner->ActivateSpawner(Fixture.Player);
	Spawner->SpawnBurst();
	TestEqual(TEXT("Legacy class uses per-class count"), Spawner->GetSpawnedCount(), 2);
	TestEqual(TEXT("Completed spawning waits for deaths"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Active);
	Fixture.DestroyEnemies(Spawner);
	TestEqual(TEXT("Legacy wave clears"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Cleared);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemySpawnerInvalidAllSettingsTest,
	"Metropia.EnemySpawner.AllClassesRejectsInvalidSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemySpawnerInvalidAllSettingsTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;
	AddExpectedError(TEXT("failed: InvalidSpawnSettings"), EAutomationExpectedErrorFlags::Contains, 6);
	for (const int32 Count : { 0, -1, MAX_int32 })
	{
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
		Spawner->ClassSelection = EMetropiaSpawnClassSelection::All;
		Spawner->EnemyClasses = { AMetropiaEnemyCharacterBase::StaticClass(), AMetropiaEnemyGhost::StaticClass() };
		Spawner->SpawnCountPerClass = Count;
		Spawner->ActivateSpawner(Fixture.Player);
		TestEqual(TEXT("Invalid count fails activation"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Failed);
		TestEqual(TEXT("Invalid count spawns nothing"), Spawner->GetSpawnedCount(), 0);
	}
	for (const int32 Count : { 0, -1, MAX_int32 })
	{
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
		Spawner->ClassSelection = EMetropiaSpawnClassSelection::All;
		Spawner->EnemyClasses = { AMetropiaEnemyCharacterBase::StaticClass(), AMetropiaEnemyGhost::StaticClass() };
		Spawner->EnemySpawnCounts = { Count, Count };
		Spawner->ActivateSpawner(Fixture.Player);
		TestEqual(TEXT("Invalid per-index counts fail activation"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Failed);
		TestEqual(TEXT("Invalid per-index counts spawn nothing"), Spawner->GetSpawnedCount(), 0);
	}
	AddExpectedError(TEXT("failed: MissingEnemyClass"), EAutomationExpectedErrorFlags::Contains, 1);
	AMetropiaEnemySpawnerActor* EmptySpawner = Fixture.CreateSpawner();
	EmptySpawner->ClassSelection = EMetropiaSpawnClassSelection::All;
	EmptySpawner->EnemyClasses = { nullptr };
	EmptySpawner->ActivateSpawner(Fixture.Player);
	TestEqual(TEXT("Empty entries fail activation"), EmptySpawner->GetSpawnerState(), EMetropiaSpawnerState::Failed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemySpawnerExistingModesTest,
	"Metropia.EnemySpawner.ExistingSelectionModesKeepTotalCounts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemySpawnerExistingModesTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;
	for (const EMetropiaSpawnClassSelection Mode : { EMetropiaSpawnClassSelection::Single, EMetropiaSpawnClassSelection::Random })
	{
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
		Spawner->ClassSelection = Mode;
		Spawner->EnemyClasses = { AMetropiaEnemyCharacterBase::StaticClass(), AMetropiaEnemyGhost::StaticClass() };
		Spawner->SingleClassIndex = 1;
		Spawner->SpawnCountPerClass = 5;
		Spawner->TotalSpawnCount = 2;
		Spawner->ActivateSpawner(Fixture.Player);
		Spawner->SpawnBurst();
		TestEqual(TEXT("Existing mode uses total count"), Spawner->GetSpawnedCount(), 2);
		if (Mode == EMetropiaSpawnClassSelection::Single)
		{
			for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : Spawner->LiveEnemies)
			{
				TestTrue(TEXT("Single mode uses selected class"), Enemy.IsValid() && Enemy->IsA<AMetropiaEnemyGhost>());
			}
		}
		Fixture.DestroyEnemies(Spawner);
		TestEqual(TEXT("Existing mode clears"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Cleared);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemySpawnerPerIndexCountsTest,
	"Metropia.EnemySpawner.PerIndexCountsPreserveIndicesAndDuplicateEntries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemySpawnerPerIndexCountsTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;
	AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
	Spawner->ClassSelection = EMetropiaSpawnClassSelection::All;
	Spawner->EnemyClasses = { nullptr, AMetropiaEnemyCharacterBase::StaticClass(), AMetropiaEnemyGhost::StaticClass() };
	Spawner->EnemySpawnCounts = { 99, 2 };
	Spawner->SpawnCountPerClass = 3;
	Spawner->SpawnPerBurst = 8;
	Spawner->ActivateSpawner(Fixture.Player);
	Spawner->SpawnBurst();
	TestEqual(TEXT("Null index does not shift count assignments"), Spawner->GetSpawnedCount(), 5);
	int32 BaseCount = 0;
	int32 GhostCount = 0;
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : Spawner->LiveEnemies)
	{
		if (Enemy.IsValid())
		{
			if (Enemy->IsA<AMetropiaEnemyGhost>())
			{
				++GhostCount;
			}
			else
			{
				++BaseCount;
			}
		}
	}
	TestEqual(TEXT("Index one uses its explicit count"), BaseCount, 2);
	TestEqual(TEXT("Unspecified index two uses the default count"), GhostCount, 3);
	Fixture.DestroyEnemies(Spawner);
	TestEqual(TEXT("Mixed explicit and default counts clear"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Cleared);

	AMetropiaEnemySpawnerActor* DuplicateSpawner = Fixture.CreateSpawner();
	DuplicateSpawner->ClassSelection = EMetropiaSpawnClassSelection::All;
	DuplicateSpawner->EnemyClasses = { AMetropiaEnemyCharacterBase::StaticClass(), AMetropiaEnemyCharacterBase::StaticClass() };
	DuplicateSpawner->EnemySpawnCounts = { 2, 5 };
	DuplicateSpawner->SpawnPerBurst = 8;
	DuplicateSpawner->ActivateSpawner(Fixture.Player);
	DuplicateSpawner->SpawnBurst();
	TestEqual(TEXT("Same class in two indices spawns the sum of both counts"), DuplicateSpawner->GetSpawnedCount(), 7);
	TestEqual(TEXT("Index zero quota is consumed"), DuplicateSpawner->AllEnemyRemainingCounts[0], 0);
	TestEqual(TEXT("Index one quota is consumed"), DuplicateSpawner->AllEnemyRemainingCounts[1], 0);
	Fixture.DestroyEnemies(DuplicateSpawner);
	TestEqual(TEXT("Duplicate entries clear after seven deaths"), DuplicateSpawner->GetSpawnerState(), EMetropiaSpawnerState::Cleared);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemySpawnerMimicImmediateWakeTest,
	"Metropia.EnemySpawner.MimicWakesImmediately",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemySpawnerMimicImmediateWakeTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;
	// 직접 배치한 미믹의 위장 상태는 유지한다.
	AMetropiaEnemyMimicChest* PlacedMimic = Fixture.World->SpawnActor<AMetropiaEnemyMimicChest>(
		FVector(-1000.f, 0.f, 100.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Placed mimic spawned"), PlacedMimic)) return false;
	PlacedMimic->SpawnDefaultController();
	// 네이티브 테스트 액터에는 기본 근접 공격의 입력 태그 에셋이 없다.
	AddExpectedError(TEXT("UMetropiaAbilitySystemComponent: InputTag is invalid for ability"), EAutomationExpectedErrorFlags::Contains, 1);
	PlacedMimic->DispatchBeginPlay();
	TestFalse(TEXT("Placed mimic stays asleep"), PlacedMimic->IsWake());
	TestTrue(TEXT("Placed mimic stays invulnerable"), IMetropiaCombatInterface::Execute_IsInvulnerable(PlacedMimic));

	AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
	Spawner->EnemyClass = AMetropiaEnemyMimicChest::StaticClass();
	Spawner->TotalSpawnCount = 1;
	Spawner->ActivateSpawner(Fixture.Player);
	Spawner->SpawnBurst();
	if (!TestEqual(TEXT("Spawner produces one mimic"), Spawner->GetSpawnedCount(), 1)) return false;
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : Spawner->LiveEnemies)
	{
		AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Enemy.Get());
		if (!TestNotNull(TEXT("Spawned enemy is a mimic"), Mimic)) return false;
		AMetropiaEnemyAIControllerBase* AI = Cast<AMetropiaEnemyAIControllerBase>(Mimic->GetController());
		if (!TestNotNull(TEXT("Mimic has AI controller"), AI)) return false;
		UBlackboardComponent* Blackboard = AI->GetBlackboardComponent();
		if (!TestNotNull(TEXT("Mimic blackboard initialized"), Blackboard)) return false;
		UBrainComponent* Brain = AI->GetBrainComponent();
		if (!TestNotNull(TEXT("Mimic brain initialized"), Brain)) return false;
		TestTrue(TEXT("Mimic wakes without interaction"), Mimic->IsWake());
		TestTrue(TEXT("Mimic combat branch enabled"), Blackboard->GetValueAsBool(TEXT("IsAwake")));
		TestTrue(TEXT("Mimic behavior tree running"), Brain->IsRunning());
		TestFalse(TEXT("Mimic invulnerability cleared"), IMetropiaCombatInterface::Execute_IsInvulnerable(Mimic));
		TestEqual(TEXT("Mimic immediately chases"), Mimic->GetState(), EEnemyState::Chase);
		TestTrue(TEXT("Spawner target retained"), Blackboard->GetValueAsObject(AI->GetPlayerKeyName()) == Fixture.Player);
		// 중복 각성과 수면 후 상호작용 각성도 검증한다.
		Mimic->Wake();
		TestTrue(TEXT("Repeated wake preserves awake state"), Mimic->IsWake());
		Mimic->Sleep();
		TestFalse(TEXT("Sleep restores dormant state"), Mimic->IsWake());
		TestTrue(TEXT("Sleep restores invulnerability"), IMetropiaCombatInterface::Execute_IsInvulnerable(Mimic));
		TestFalse(TEXT("Sleep stops behavior tree"), Brain->IsRunning());
		TestTrue(TEXT("Interaction wakes sleeping mimic"), Mimic->TryWorldInteract_Implementation(Fixture.Player));
		TestTrue(TEXT("Interaction restarts behavior tree"), Brain->IsRunning());
	}
	TestTrue(TEXT("Placed mimic wakes through interaction"), PlacedMimic->TryWorldInteract_Implementation(Fixture.Player));
	Fixture.DestroyEnemies(Spawner);
	TestEqual(TEXT("Mimic wave clears after destruction"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Cleared);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaExitCallButtonTest,
	"Metropia.ExitCallButton.CompletionConditions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaExitCallButtonTest::RunTest(const FString& Parameters)
{
	const EMetropiaExitCompletionCondition Conditions[] = {
		EMetropiaExitCompletionCondition::TimeElapsed,
		EMetropiaExitCompletionCondition::AllEnemiesDead,
		EMetropiaExitCompletionCondition::TimeElapsedOrAllEnemiesDead
	};
	for (EMetropiaExitCompletionCondition Condition : Conditions)
	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
		FindFProperty<FClassProperty>(Spawner->GetClass(), TEXT("EnemyClass"))->SetObjectPropertyValue_InContainer(
			Spawner, AMetropiaEnemyCharacterBase::StaticClass());
		FindFProperty<FIntProperty>(Spawner->GetClass(), TEXT("TotalSpawnCount"))->SetPropertyValue_InContainer(Spawner, 2);
		FindFProperty<FFloatProperty>(Spawner->GetClass(), TEXT("FirstBurstDelay"))->SetPropertyValue_InContainer(Spawner, 1.f);
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = Spawner;
		Button->CompletionCondition = Condition;
		Button->ExitOpenDelay = 0.05f;
		Button->PostInitializeComponents();
		Button->DispatchBeginPlay();

		// 호출 전에 외부 완료 알림이 발생해도 문을 열지 않는다.
		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		TestFalse(TEXT("Completion before interaction is ignored"), Button->bExitReady);
		TestFalse(TEXT("Invalid interactor rejected"), Button->TryWorldInteract_Implementation(nullptr));
		TestTrue(TEXT("Valid interaction starts encounter"), Button->TryWorldInteract_Implementation(Fixture.Player));
		TestFalse(TEXT("Repeated interaction rejected"), Button->TryWorldInteract_Implementation(Fixture.Player));
		Fixture.World->GetTimerManager().Tick(0.f);
		++GFrameCounter;
		Fixture.World->GetTimerManager().Tick(0.1f);
		TestEqual(TEXT("Only time conditions open before spawning"), Button->bExitReady,
			Condition != EMetropiaExitCompletionCondition::AllEnemiesDead);
		TestEqual(TEXT("Spawner remains active after timeout"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Active);
		TestEqual(TEXT("Delayed burst has not spawned yet"), Spawner->GetSpawnedCount(), 0);

		// 시간으로 열린 이후에도 실제 예약 소환이 실행되는지 확인한다.
		Fixture.World->GetTimerManager().Tick(0.f);
		++GFrameCounter;
		Fixture.World->GetTimerManager().Tick(1.1f);
		TestEqual(TEXT("Reserved enemies still spawn"), Spawner->GetSpawnedCount(), 2);
		Fixture.DestroyEnemies(Spawner);
		TestTrue(TEXT("Every condition eventually completes"), Button->bExitReady);
		TestFalse(TEXT("Completed button rejects interaction"), Button->TryWorldInteract_Implementation(Fixture.Player));
	}

	for (EMetropiaExitCompletionCondition Condition : Conditions)
	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
		FindFProperty<FClassProperty>(Spawner->GetClass(), TEXT("EnemyClass"))->SetObjectPropertyValue_InContainer(
			Spawner, AMetropiaEnemyCharacterBase::StaticClass());
		FindFProperty<FIntProperty>(Spawner->GetClass(), TEXT("TotalSpawnCount"))->SetPropertyValue_InContainer(Spawner, 2);
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = Spawner;
		Button->CompletionCondition = Condition;
		Button->ExitOpenDelay = 10.f;
		TestTrue(TEXT("Interaction without BeginPlay still binds events"), Button->TryWorldInteract_Implementation(Fixture.Player));
		Fixture.World->GetTimerManager().Tick(0.f);
		++GFrameCounter;
		Fixture.World->GetTimerManager().Tick(0.1f);
		Fixture.DestroyEnemies(Spawner);
		TestEqual(TEXT("Only kill conditions open on early clear"), Button->bExitReady,
			Condition != EMetropiaExitCompletionCondition::TimeElapsed);
		Fixture.World->GetTimerManager().Tick(0.f);
		++GFrameCounter;
		Fixture.World->GetTimerManager().Tick(11.f);
		TestTrue(TEXT("Time-only condition completes at deadline"), Button->bExitReady);
	}

	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		TestFalse(TEXT("Missing spawner rejected"), Button->TryWorldInteract_Implementation(Fixture.Player));
		Button->WaveSpawner = Fixture.CreateSpawner();
		Button->ExitOpenDelay = 0.f;
		AddExpectedError(TEXT("MissingEnemyClass"), EAutomationExpectedErrorFlags::Contains, 2);
		TestFalse(TEXT("Activation failure rejected"), Button->TryWorldInteract_Implementation(Fixture.Player));
		TestFalse(TEXT("Activation failure keeps exit closed"), Button->bExitReady);
		TestFalse(TEXT("Activation failure does not record successful call"), Button->bCallStarted);
	}

	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
		FindFProperty<FClassProperty>(Spawner->GetClass(), TEXT("EnemyClass"))->SetObjectPropertyValue_InContainer(
			Spawner, AMetropiaEnemyCharacterBase::StaticClass());
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = Spawner;
		Button->ExitOpenDelay = 1.f;
		Button->PostInitializeComponents();
		Button->DispatchBeginPlay();
		TestTrue(TEXT("Failure scenario starts"), Button->TryWorldInteract_Implementation(Fixture.Player));
		Spawner->OnSpawnFailed.Broadcast(TEXT("TestFailure"));
		Fixture.World->GetTimerManager().Tick(0.f);
		++GFrameCounter;
		Fixture.World->GetTimerManager().Tick(2.f);
		TestFalse(TEXT("Runtime failure cancels opening timer"), Button->bExitReady);
		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		TestFalse(TEXT("Failure also blocks kill completion"), Button->bExitReady);
		Button->Destroy();
		TestFalse(TEXT("Destroyed button unbinds completion"), Spawner->OnAllSpawnedEnemyDead.IsBound());
		TestFalse(TEXT("Destroyed button unbinds failure"), Spawner->OnSpawnFailed.IsBound());
	}
	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
		FindFProperty<FClassProperty>(Spawner->GetClass(), TEXT("EnemyClass"))->SetObjectPropertyValue_InContainer(
			Spawner, AMetropiaEnemyCharacterBase::StaticClass());
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = Spawner;
		Button->CompletionCondition = EMetropiaExitCompletionCondition::TimeElapsed;
		Button->ExitOpenDelay = -1.f;
		TestFalse(TEXT("Negative delay rejected"), Button->TryWorldInteract_Implementation(Fixture.Player));
		Button->ExitOpenDelay = 0.f;
		TestTrue(TEXT("Zero delay accepted"), Button->TryWorldInteract_Implementation(Fixture.Player));
		TestTrue(TEXT("Zero delay opens immediately"), Button->bExitReady);
		TestEqual(TEXT("Immediate opening retains active spawner"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Active);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCallButtonWaitingSequenceTest,
	"Metropia.CallButtonSequence.PlayStopRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCallButtonWaitingSequenceTest::RunTest(const FString& Parameters)
{
	// 두 버튼에서 완료, 실패, 종료, 단발 재생, 상태 유지, 외부 재생을 각각 검증한다.
	for (bool bTrain : { false, true })
	{
		for (int32 Scenario = 0; Scenario < 6; ++Scenario)
		{
			FMetropiaEnemySpawnerTestWorld Fixture;
			AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateSpawner();
			FindFProperty<FClassProperty>(Spawner->GetClass(), TEXT("EnemyClass"))->SetObjectPropertyValue_InContainer(
				Spawner, AMetropiaEnemyCharacterBase::StaticClass());
			FindFProperty<FFloatProperty>(Spawner->GetClass(), TEXT("FirstBurstDelay"))->SetPropertyValue_InContainer(Spawner, 10.f);

			AActor* AnimatedActor = Fixture.World->SpawnActor<AActor>();
			AnimatedActor->CustomTimeDilation = 1.f;
			ULevelSequence* Sequence = NewObject<ULevelSequence>();
			Sequence->Initialize();
			UMovieScene* Scene = Sequence->GetMovieScene();
			Scene->SetTickResolutionDirectly(FFrameRate(30, 1));
			Scene->SetDisplayRate(FFrameRate(30, 1));
			Scene->SetPlaybackRange(0, 15);
			const FGuid Binding = Scene->AddPossessable(TEXT("AnimatedActor"), AActor::StaticClass());
			UMovieSceneFloatTrack* Track = Scene->AddTrack<UMovieSceneFloatTrack>(Binding);
			Track->SetPropertyNameAndPath(TEXT("CustomTimeDilation"), TEXT("CustomTimeDilation"));
			UMovieSceneFloatSection* Section = CastChecked<UMovieSceneFloatSection>(Track->CreateNewSection());
			Section->SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(15)));
			Section->SetCompletionMode(Scenario == 4 ? EMovieSceneCompletionMode::KeepState : EMovieSceneCompletionMode::RestoreState);
			Section->GetChannel().SetDefault(0.25f);
			Track->AddSection(*Section);
			ALevelSequenceActor* SequenceActor = nullptr;
			ULevelSequencePlayer* Player = ULevelSequencePlayer::CreateLevelSequencePlayer(
				Fixture.World, Sequence, FMovieSceneSequencePlaybackSettings(), SequenceActor);
			if (!TestNotNull(TEXT("Sequence player created"), Player)) return false;
			SequenceActor->SetBinding(FMovieSceneObjectBindingID(UE::MovieScene::FRelativeObjectBindingID(Binding)), { AnimatedActor });

			AActor* Button = nullptr;
			if (bTrain)
			{
				AMetropiaTrainCallButtonActor* TrainButton = Fixture.World->SpawnActor<AMetropiaTrainCallButtonActor>();
				TrainButton->TargetTrain = Fixture.World->SpawnActor<AMetropiaTrainArea>();
				TrainButton->WaveSpawner = Spawner;
				TrainButton->WaitingSequenceActor = SequenceActor;
				TrainButton->bLoopWaitingSequence = Scenario != 3;
				Button = TrainButton;
			}
			else
			{
				AMetropiaExitCallButtonActor* ExitButton = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
				ExitButton->WaveSpawner = Spawner;
				ExitButton->WaitingSequenceActor = SequenceActor;
				ExitButton->bLoopWaitingSequence = Scenario != 3;
				ExitButton->ExitOpenDelay = 5.f;
				Button = ExitButton;
			}
			Button->PostInitializeComponents();
			Button->DispatchBeginPlay();
			if (Scenario == 5) Player->PlayLooping(-1);
			TestTrue(TEXT("Button starts wave"), IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Button, Fixture.Player));
			TestTrue(TEXT("Waiting sequence playing"), Player->IsPlaying());
			TestEqual(TEXT("Sequence applies actor property"), AnimatedActor->CustomTimeDilation, 0.25f);
			TestFalse(TEXT("Repeated button call rejected"), IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Button, Fixture.Player));

			Player->Update(0.6f);
			TestEqual(TEXT("Single play finishes; loop stays active"), Player->IsPlaying(), Scenario != 3);
			if (Scenario == 1)
			{
				Spawner->OnSpawnFailed.Broadcast(TEXT("TestSequenceFailure"));
			}
			else if (Scenario == 2)
			{
				Button->Destroy();
			}
			else
			{
				Spawner->OnAllSpawnedEnemyDead.Broadcast();
			}
			TestEqual(TEXT("Only externally started sequence remains playing"), Player->IsPlaying(), Scenario == 5);
			if (Scenario == 5) Player->Stop();
			TestEqual(TEXT("Completion mode controls property restoration"), AnimatedActor->CustomTimeDilation, Scenario == 4 ? 0.25f : 1.f);
			if (IsValid(Button)) Button->Destroy();
			SequenceActor->Destroy();
		}
	}

	// 열차를 즉시 호출하는 경로에는 대기 연출이 없으며 반복 호출을 막는다.
	FMetropiaEnemySpawnerTestWorld Fixture;
	AMetropiaTrainCallButtonActor* TrainButton = Fixture.World->SpawnActor<AMetropiaTrainCallButtonActor>();
	TrainButton->TargetTrain = Fixture.World->SpawnActor<AMetropiaTrainArea>();
	TestTrue(TEXT("Train without spawner starts"), TrainButton->TryWorldInteract_Implementation(Fixture.Player));
	TestFalse(TEXT("Train without spawner rejects repeated call"), TrainButton->TryWorldInteract_Implementation(Fixture.Player));
	return true;
}

#endif
