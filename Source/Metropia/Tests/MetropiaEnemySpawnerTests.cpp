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
#include "Metropia/Actor/BattleBoard/MetropiaCorridorBase.h"
#include "Metropia/Actor/Environment/MetropiaTrainArea.h"
#include "Metropia/Actor/Environment/MetropiaTrainAutoArrivalActor.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "MovieSceneObjectBindingID.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Components/BoxComponent.h"
#include "Components/TimelineComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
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

	AMetropiaEnemySpawnerActor* CreateExitSpawner(int32 Count = 2, int32 Threshold = 0,
		AMetropiaEnemySpawnerActor* Next = nullptr)
	{
		AMetropiaEnemySpawnerActor* Spawner = CreateSpawner();
		Spawner->EnemyClass = AMetropiaEnemyCharacterBase::StaticClass();
		Spawner->TotalSpawnCount = Count;
		Spawner->ClearThreshold = Threshold;
		Spawner->NextSpawner = Next;
		Spawner->NextWaveDelay = 0.25f;
		return Spawner;
	}

	void SpawnWave(AMetropiaEnemySpawnerActor* Spawner) { Spawner->SpawnBurst(); }

	void AdvanceTime(float Seconds)
	{
		World->GetTimerManager().Tick(0.f);
		++GFrameCounter;
		World->GetTimerManager().Tick(Seconds);
	}

	AMetropiaEnemySpawnerActor* CreateTriggerSpawner(AMetropiaEnemySpawnerActor* Next)
	{
		AMetropiaEnemySpawnerActor* Spawner = CreateExitSpawner(2, 0, Next);
		Spawner->bIsOnlyTrigger = true;
		return Spawner;
	}

	void LinkSpawner(AMetropiaEnemySpawnerActor* From, AMetropiaEnemySpawnerActor* To)
	{
		From->NextSpawner = To;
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
		AddExpectedError(TEXT("has no wave spawner"), EAutomationExpectedErrorFlags::Contains, 1);
		TestTrue(TEXT("Missing spawner opens immediately"), Button->TryWorldInteract_Implementation(Fixture.Player));
		TestTrue(TEXT("Missing spawner marks exit ready"), Button->bExitReady);
		TestTrue(TEXT("Missing spawner records call"), Button->bCallStarted);
		TestFalse(TEXT("Repeated call without spawner rejected"), Button->TryWorldInteract_Implementation(Fixture.Player));
	}

	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaExitCallPendingSpawnTest,
	"Metropia.ExitCallButton.ThresholdAndPendingSpawns",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaExitCallPendingSpawnTest::RunTest(const FString& Parameters)
{
	for (EMetropiaExitCompletionCondition Condition : { EMetropiaExitCompletionCondition::AllEnemiesDead,
		EMetropiaExitCompletionCondition::TimeElapsedOrAllEnemiesDead, EMetropiaExitCompletionCondition::TimeElapsed })
	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateExitSpawner(3, 3);
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = Spawner;
		Button->CompletionCondition = Condition;
		Button->ExitOpenDelay = 10.f;
		TestFalse(TEXT("Inactive spawner is not complete"), Spawner->AreAllPlannedEnemiesDead());
		TestTrue(TEXT("Call starts"), Button->TryWorldInteract_Implementation(Fixture.Player));
		Fixture.SpawnWave(Spawner);
		TestEqual(TEXT("First burst spawns two of three"), Spawner->GetSpawnedCount(), 2);
		Fixture.DestroyEnemies(Spawner);
		TestFalse(TEXT("Zero alive with pending quota stays closed"), Button->bExitReady);
		TestFalse(TEXT("Pending quota is not complete"), Spawner->AreAllPlannedEnemiesDead());
		Fixture.SpawnWave(Spawner);
		TestEqual(TEXT("Threshold clears wave with survivor"), Spawner->GetSpawnerState(), EMetropiaSpawnerState::Cleared);
		TestEqual(TEXT("One enemy remains"), Spawner->GetAliveCount(), 1);
		TestFalse(TEXT("Threshold does not open exit"), Button->bExitReady);
		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		TestFalse(TEXT("Notification alone cannot bypass survivor check"), Button->bExitReady);
		Fixture.DestroyEnemies(Spawner);
		TestTrue(TEXT("All planned enemies are now dead"), Spawner->AreAllPlannedEnemiesDead());
		TestEqual(TEXT("Kill conditions complete on last enemy"), Button->bExitReady,
			Condition != EMetropiaExitCompletionCondition::TimeElapsed);
		Fixture.AdvanceTime(11.f);
		TestTrue(TEXT("Time-only still completes at deadline"), Button->bExitReady);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaExitCallChainedWaveTest,
	"Metropia.ExitCallButton.ChainedWaveDeaths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaExitCallChainedWaveTest::RunTest(const FString& Parameters)
{
	for (EMetropiaExitCompletionCondition Condition : { EMetropiaExitCompletionCondition::AllEnemiesDead,
		EMetropiaExitCompletionCondition::TimeElapsedOrAllEnemiesDead, EMetropiaExitCompletionCondition::TimeElapsed })
	{
		for (bool bFirstWaveDiesFirst : { false, true })
		{
			FMetropiaEnemySpawnerTestWorld Fixture;
			AMetropiaEnemySpawnerActor* Last = Fixture.CreateExitSpawner(2, 2);
			AMetropiaEnemySpawnerActor* First = Fixture.CreateExitSpawner(2, 2, Last);
			AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
			Button->WaveSpawner = First;
			Button->CompletionCondition = Condition;
			Button->ExitOpenDelay = 10.f;
			Button->PostInitializeComponents();
			Button->DispatchBeginPlay();
			TestTrue(TEXT("Chained call starts"), Button->TryWorldInteract_Implementation(Fixture.Player));
			Fixture.SpawnWave(First);
			TestEqual(TEXT("First wave advances while enemies live"), First->GetAliveCount(), 2);
			TestEqual(TEXT("Next wave waits for its delay"), Last->GetSpawnerState(), EMetropiaSpawnerState::Inactive);
			if (bFirstWaveDiesFirst) Fixture.DestroyEnemies(First);
			TestFalse(TEXT("Inactive next wave prevents early exit"), Button->bExitReady);
			Fixture.AdvanceTime(0.3f);
			TestEqual(TEXT("Next wave activates on schedule"), Last->GetSpawnerState(), EMetropiaSpawnerState::Active);
			Fixture.SpawnWave(Last);
			TestEqual(TEXT("Last wave spawns its full quota"), Last->GetSpawnedCount(), 2);
			TestFalse(TEXT("Last wave threshold is not full encounter death"), Button->bExitReady);
			Fixture.DestroyEnemies(Last);
			if (!bFirstWaveDiesFirst)
			{
				TestFalse(TEXT("Earlier wave survivors keep exit closed"), Button->bExitReady);
				// 호출 후 설정 변경은 이미 추적 중인 웨이브와 완료 조건에 영향을 주지 않는다.
				Button->WaveSpawner = nullptr;
				Button->CompletionCondition = EMetropiaExitCompletionCondition::TimeElapsed;
				Fixture.DestroyEnemies(First);
			}
			TestEqual(TEXT("All waves dead completes kill conditions"), Button->bExitReady,
				Condition != EMetropiaExitCompletionCondition::TimeElapsed);
			TestFalse(TEXT("Repeated call rejected"), Button->TryWorldInteract_Implementation(Fixture.Player));
			Fixture.AdvanceTime(11.f);
			TestTrue(TEXT("Deadline still completes time-only call"), Button->bExitReady);
			Button->Destroy();
			TestFalse(TEXT("First wave death listener removed"), First->OnAllSpawnedEnemyDead.IsBound());
			TestFalse(TEXT("Last wave death listener removed"), Last->OnAllSpawnedEnemyDead.IsBound());
			TestFalse(TEXT("Last wave failure listener removed"), Last->OnSpawnFailed.IsBound());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaExitCallChainFailureTest,
	"Metropia.ExitCallButton.ChainedWaveFailure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaExitCallChainFailureTest::RunTest(const FString& Parameters)
{
	for (EMetropiaExitCompletionCondition Condition : { EMetropiaExitCompletionCondition::AllEnemiesDead,
		EMetropiaExitCompletionCondition::TimeElapsedOrAllEnemiesDead, EMetropiaExitCompletionCondition::TimeElapsed })
	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* Invalid = Fixture.CreateSpawner();
		AMetropiaEnemySpawnerActor* First = Fixture.CreateExitSpawner(2, 2, Invalid);
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = First;
		Button->CompletionCondition = Condition;
		Button->ExitOpenDelay = 1.f;
		TestTrue(TEXT("Call starts before downstream failure"), Button->TryWorldInteract_Implementation(Fixture.Player));
		Fixture.SpawnWave(First);
		AddExpectedError(TEXT("MissingEnemyClass"), EAutomationExpectedErrorFlags::Contains, 2);
		Fixture.AdvanceTime(0.3f);
		TestEqual(TEXT("Next spawner fails during activation"), Invalid->GetSpawnerState(), EMetropiaSpawnerState::Failed);
		Fixture.DestroyEnemies(First);
		Fixture.AdvanceTime(2.f);
		TestFalse(TEXT("Downstream failure blocks deaths and cancels timer"), Button->bExitReady);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaExitCallChainValidationTest,
	"Metropia.ExitCallButton.ChainValidationAndTrigger",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaExitCallChainValidationTest::RunTest(const FString& Parameters)
{
	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* First = Fixture.CreateExitSpawner();
		AMetropiaEnemySpawnerActor* Last = Fixture.CreateExitSpawner(2, 0, First);
		Fixture.LinkSpawner(First, Last);
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = First;
		AddExpectedError(TEXT("cyclic wave spawner chain"), EAutomationExpectedErrorFlags::Contains, 1);
		TestFalse(TEXT("Cycle rejected without activating encounter"), Button->TryWorldInteract_Implementation(Fixture.Player));
		TestFalse(TEXT("Cycle does not record successful call"), Button->bCallStarted);
		TestFalse(TEXT("Cycle leaves no partial listener"), First->OnAllSpawnedEnemyDead.IsBound());
		Fixture.LinkSpawner(Last, nullptr);
		TestTrue(TEXT("Corrected chain can start"), Button->TryWorldInteract_Implementation(Fixture.Player));
	}
	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* Last = Fixture.CreateExitSpawner(1);
		AMetropiaEnemySpawnerActor* Trigger = Fixture.CreateTriggerSpawner(Last);
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = Trigger;
		Button->CompletionCondition = EMetropiaExitCompletionCondition::AllEnemiesDead;
		TestTrue(TEXT("Trigger-only first wave starts"), Button->TryWorldInteract_Implementation(Fixture.Player));
		TestTrue(TEXT("Empty trigger completes its own quota"), Trigger->AreAllPlannedEnemiesDead());
		TestFalse(TEXT("Empty trigger does not skip next wave"), Button->bExitReady);
		Fixture.AdvanceTime(0.3f);
		Fixture.SpawnWave(Last);
		Fixture.DestroyEnemies(Last);
		TestTrue(TEXT("Trigger chain completes after actual last enemy"), Button->bExitReady);
	}
	{
		FMetropiaEnemySpawnerTestWorld Fixture;
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateExitSpawner();
		AMetropiaExitCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaExitCallButtonActor>();
		Button->WaveSpawner = Spawner;
		Button->CompletionCondition = EMetropiaExitCompletionCondition::AllEnemiesDead;
		TestTrue(TEXT("Forced cleanup scenario starts"), Button->TryWorldInteract_Implementation(Fixture.Player));
		Fixture.SpawnWave(Spawner);
		Spawner->KillAll();
		TestFalse(TEXT("Forced cleanup is not natural completion"), Spawner->AreAllPlannedEnemiesDead());
		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		TestFalse(TEXT("Forced cleanup cannot open kill-only exit"), Button->bExitReady);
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
			AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateExitSpawner();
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
			else if (bTrain)
			{
				Spawner->OnAllSpawnedEnemyDead.Broadcast();
			}
			else
			{
				Fixture.SpawnWave(Spawner);
				Fixture.DestroyEnemies(Spawner);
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

namespace
{
	// 열차 중심과 그 옆(열차 영역 밖)에 소환 위치를 둔 자동 도착 액터를 만든다. 열차 영역은 기본 박스(반경 32)다.
	struct FTrainAutoArrivalSetup
	{
		AMetropiaTrainArea* Train = nullptr;
		AMetropiaTrainAutoArrivalActor* Arrival = nullptr;
	};

	FTrainAutoArrivalSetup CreateTrainAutoArrival(FMetropiaEnemySpawnerTestWorld& Fixture, int32 PassengerCount,
		const FVector& TrainLocation = FVector(1000.f, 0.f, 100.f))
	{
		FTrainAutoArrivalSetup Setup;
		Setup.Train = Fixture.World->SpawnActor<AMetropiaTrainArea>(TrainLocation, FRotator::ZeroRotator);
		Setup.Arrival = Fixture.World->SpawnActor<AMetropiaTrainAutoArrivalActor>();
		Setup.Arrival->TargetTrain = Setup.Train;
		Setup.Arrival->Passengers = { { AMetropiaEnemyCharacterBase::StaticClass(), PassengerCount } };
		for (int32 Index = 0; Index < PassengerCount; ++Index)
		{
			Setup.Arrival->SpawnPoints.Add(Fixture.World->SpawnActor<ATargetPoint>(
				TrainLocation + FVector(0.f, 100.f * Index, 0.f), FRotator::ZeroRotator));
		}
		return Setup;
	}

	AMetropiaEnemyAIControllerBase* GetPassengerAI(const AMetropiaEnemyCharacterBase* Enemy)
	{
		return IsValid(Enemy) ? Cast<AMetropiaEnemyAIControllerBase>(Enemy->GetController()) : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainAutoArrivalDisembarkTest,
	"Metropia.TrainAutoArrival.HoldUntilArrivalThenChaseOutOfTrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainAutoArrivalDisembarkTest::RunTest(const FString& Parameters)
{
	// 도착 전에는 몬스터가 추격 차단 + BT 정지로 대기하고, 도착 신호 뒤 지연이 지나면 플레이어를 추격하며,
	// 열차 영역 밖으로 나가면 하차 완료로 끝나야 한다.
	FMetropiaEnemySpawnerTestWorld Fixture;
	FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 1);
	AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
	Arrival->DisembarkStartDelay = 0.1f;
	Arrival->ReleaseInterval = 0.f;
	Arrival->DisembarkTimeout = 10.f;

	TestTrue(TEXT("Train volume contains its center"), Setup.Train->IsLocationInsideTrain(FVector(1000.f, 0.f, 100.f)));
	TestFalse(TEXT("Train volume excludes far location"), Setup.Train->IsLocationInsideTrain(FVector(5000.f, 0.f, 100.f)));

	TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
	TestTrue(TEXT("Auto arrival is running"), Arrival->IsRunning());
	TestFalse(TEXT("Running auto arrival rejects repeated start"), Arrival->StartAutoArrival());
	if (!TestEqual(TEXT("One passenger spawned"), Arrival->PassengerList.Num(), 1)) return false;

	AMetropiaEnemyCharacterBase* Enemy = Arrival->PassengerList[0].Enemy.Get();
	AMetropiaEnemyAIControllerBase* AI = GetPassengerAI(Enemy);
	if (!TestNotNull(TEXT("Passenger has AI controller"), AI)) return false;
	TestTrue(TEXT("Passenger spawned inside train"), Setup.Train->IsLocationInsideTrain(Enemy->GetActorLocation()));
	TestTrue(TEXT("Passenger chase is blocked before arrival"), Enemy->IsChaseBlocked());
	TestEqual(TEXT("Passenger waits in idle"), Enemy->GetState(), EEnemyState::Idle);
	TestTrue(TEXT("Passenger behavior tree is paused"), AI->GetBrainComponent() && AI->GetBrainComponent()->IsPaused());
	TestTrue(TEXT("Passenger has no chase target"), AI->GetBlackboardComponent()->GetValueAsObject(AI->GetPlayerKeyName()) == nullptr);

	Fixture.AdvanceTime(5.f);
	TestTrue(TEXT("Passenger stays held until the train arrives"), Enemy->IsChaseBlocked() && Arrival->IsRunning());

	Setup.Train->OnTrainArrived.Broadcast();
	Fixture.AdvanceTime(0.05f);
	TestTrue(TEXT("Passenger stays held during start delay"), Enemy->IsChaseBlocked());

	Fixture.AdvanceTime(0.1f);
	TestFalse(TEXT("Passenger chase block is lifted"), Enemy->IsChaseBlocked());
	TestEqual(TEXT("Passenger chases"), Enemy->GetState(), EEnemyState::Chase);
	TestTrue(TEXT("Passenger behavior tree resumes"), AI->GetBrainComponent() && !AI->GetBrainComponent()->IsPaused());
	TestTrue(TEXT("Passenger targets the player"), AI->GetBlackboardComponent()->GetValueAsObject(AI->GetPlayerKeyName()) == Fixture.Player);
	TestTrue(TEXT("Still disembarking while inside the train"), Arrival->IsRunning());

	Enemy->SetActorLocation(FVector(5000.f, 0.f, 100.f));
	Fixture.AdvanceTime(0.3f);
	TestFalse(TEXT("Disembark finishes once everyone is outside the train"), Arrival->IsRunning());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainAutoArrivalTimeoutTest,
	"Metropia.TrainAutoArrival.TimeoutReleasesRemainingPassengers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainAutoArrivalTimeoutTest::RunTest(const FString& Parameters)
{
	// 한 마리씩 풀어 주는 도중 시간이 초과되면 아직 풀지 못한 몬스터도 풀고 완료 처리해야 한다.
	FMetropiaEnemySpawnerTestWorld Fixture;
	FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 2);
	AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
	Arrival->DisembarkStartDelay = 0.f;
	Arrival->ReleaseInterval = 10.f;
	Arrival->DisembarkTimeout = 1.f;

	TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
	if (!TestEqual(TEXT("Two passengers spawned"), Arrival->PassengerList.Num(), 2)) return false;
	AMetropiaEnemyCharacterBase* First = Arrival->PassengerList[0].Enemy.Get();
	AMetropiaEnemyCharacterBase* Second = Arrival->PassengerList[1].Enemy.Get();
	if (!TestNotNull(TEXT("First passenger"), First) || !TestNotNull(TEXT("Second passenger"), Second)) return false;

	Setup.Train->OnTrainArrived.Broadcast();
	TestFalse(TEXT("First passenger is released immediately"), First->IsChaseBlocked());
	TestTrue(TEXT("Second passenger waits for its turn"), Second->IsChaseBlocked());
	TestTrue(TEXT("Still running"), Arrival->IsRunning());

	Fixture.AdvanceTime(1.5f);
	TestFalse(TEXT("Timeout finishes the disembark"), Arrival->IsRunning());
	TestFalse(TEXT("Timeout releases the remaining passenger"), Second->IsChaseBlocked());

	TestTrue(TEXT("One-shot arrival rejects another start"), !Arrival->StartAutoArrival());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainAutoArrivalNoPlayerTest,
	"Metropia.TrainAutoArrival.ReleaseWithoutPlayerRetriesChase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainAutoArrivalNoPlayerTest::RunTest(const FString& Parameters)
{
	// 플레이어가 없어도 도착/하차 흐름이 멈추지 않고, 플레이어가 나타나면 추격을 시작해야 한다.
	FMetropiaEnemySpawnerTestWorld Fixture;
	Fixture.Player->Destroy();
	FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 1);
	AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
	Arrival->DisembarkStartDelay = 0.f;
	Arrival->DisembarkTimeout = 10.f;

	TestTrue(TEXT("Auto arrival starts without a player"), Arrival->StartAutoArrival());
	if (!TestEqual(TEXT("Passenger spawned"), Arrival->PassengerList.Num(), 1)) return false;
	AMetropiaEnemyCharacterBase* Enemy = Arrival->PassengerList[0].Enemy.Get();
	AMetropiaEnemyAIControllerBase* AI = GetPassengerAI(Enemy);
	if (!TestNotNull(TEXT("Passenger has AI controller"), AI)) return false;

	Setup.Train->OnTrainArrived.Broadcast();
	TestFalse(TEXT("Passenger is released without a player"), Enemy->IsChaseBlocked());
	TestTrue(TEXT("Passenger behavior tree resumes"), AI->GetBrainComponent() && !AI->GetBrainComponent()->IsPaused());
	TestNotEqual(TEXT("Passenger cannot chase yet"), Enemy->GetState(), EEnemyState::Chase);

	Fixture.Player = Fixture.World->SpawnActor<AMetropiaCharacter>();
	Fixture.AdvanceTime(0.3f);
	TestEqual(TEXT("Passenger chases once the player appears"), Enemy->GetState(), EEnemyState::Chase);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainAutoArrivalClearThresholdTest,
	"Metropia.TrainAutoArrival.ClearThresholdCountsAlivePassengers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainAutoArrivalClearThresholdTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;

	// 살아 있는 몬스터가 ClearThreshold 이하가 되면 OnPassengersCleared를 한 번 알려야 한다. (스포너의 ClearThreshold와 같다.)
	for (const int32 Threshold : { 1, 0 })
	{
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 2, FVector(30000.f + Threshold * 10000.f, 0.f, 100.f));
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
		Arrival->ClearThreshold = Threshold;

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("Two passengers are alive"), Arrival->GetAlivePassengerCount(), 2)) return false;
		TestFalse(TEXT("Not cleared while everyone is alive"), Arrival->bPassengersClearedBroadcast);

		Arrival->PassengerList[0].Enemy->Destroy();
		TestEqual(TEXT("One passenger is alive"), Arrival->GetAlivePassengerCount(), 1);
		TestEqual(FString::Printf(TEXT("Threshold %d decides whether one survivor clears"), Threshold),
			Arrival->bPassengersClearedBroadcast, Threshold == 1);

		Arrival->PassengerList[1].Enemy->Destroy();
		TestEqual(TEXT("No passenger is alive"), Arrival->GetAlivePassengerCount(), 0);
		TestTrue(TEXT("Cleared once everyone is gone"), Arrival->bPassengersClearedBroadcast);
	}

	// 소환한 몬스터가 없으면 시작 직후 알린다.
	{
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 0, FVector(60000.f, 0.f, 100.f));
		TestTrue(TEXT("Auto arrival without passengers starts"), Setup.Arrival->StartAutoArrival());
		TestTrue(TEXT("Cleared right away without passengers"), Setup.Arrival->bPassengersClearedBroadcast);
	}
	return true;
}

namespace
{
	// ButtonTargetPoint는 비공개이므로 리플렉션으로 지정한다. 지정해야 MoveToButtonPoint가 이동을 시작한다.
	void SetTrainButtonPoint(AMetropiaTrainArea* Train, AActor* Point)
	{
		if (FObjectProperty* Property = FindFProperty<FObjectProperty>(AMetropiaTrainArea::StaticClass(), TEXT("ButtonTargetPoint")))
		{
			Property->SetObjectPropertyValue_InContainer(Train, Point);
		}
	}

	bool IsTrainMoving(const AMetropiaTrainArea* Train)
	{
		const UTimelineComponent* Timeline = Train->FindComponentByClass<UTimelineComponent>();
		return Timeline && Timeline->IsPlaying();
	}

	AMetropiaTrainCallButtonActor* CreateTrainCallButton(FMetropiaEnemySpawnerTestWorld& Fixture, AMetropiaTrainArea* Train)
	{
		SetTrainButtonPoint(Train, Fixture.Points[0]);
		AMetropiaTrainCallButtonActor* Button = Fixture.World->SpawnActor<AMetropiaTrainCallButtonActor>();
		Button->TargetTrain = Train;
		return Button;
	}

	// 몬스터 열차(AutoArrival의 열차)와 버튼의 열차를 서로 다른 열차로 만든다. 스포너 소환 위치와 겹치지 않도록 멀리 둔다.
	struct FTrainCallSetup
	{
		FTrainAutoArrivalSetup Monster;
		AMetropiaTrainArea* CallTrain = nullptr;
		AMetropiaTrainCallButtonActor* Button = nullptr;
	};

	FTrainCallSetup CreateTrainCall(FMetropiaEnemySpawnerTestWorld& Fixture, int32 PassengerCount, const FVector& Base)
	{
		FTrainCallSetup Setup;
		Setup.Monster = CreateTrainAutoArrival(Fixture, PassengerCount, Base);
		SetTrainButtonPoint(Setup.Monster.Train, Fixture.Points[1]);
		Setup.CallTrain = Fixture.World->SpawnActor<AMetropiaTrainArea>(Base + FVector(0.f, 8000.f, 0.f), FRotator::ZeroRotator);
		Setup.Button = CreateTrainCallButton(Fixture, Setup.CallTrain);
		Setup.Button->AutoArrival = Setup.Monster.Arrival;
		return Setup;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainCallWithoutAutoArrivalTest,
	"Metropia.TrainCall.WithoutAutoArrivalOnlyCallsTrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainCallWithoutAutoArrivalTest::RunTest(const FString& Parameters)
{
	// AutoArrival이 비어 있으면 기존처럼 열차만 부르고 몬스터는 소환하지 않는다.
	FMetropiaEnemySpawnerTestWorld Fixture;
	FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 1);
	AMetropiaTrainCallButtonActor* Button = CreateTrainCallButton(Fixture, Setup.Train);

	TestFalse(TEXT("Train is idle before the call"), IsTrainMoving(Setup.Train));
	TestTrue(TEXT("Call starts"), Button->TryWorldInteract_Implementation(Fixture.Player));
	TestTrue(TEXT("Train is called"), IsTrainMoving(Setup.Train));
	TestFalse(TEXT("Unreferenced auto arrival stays idle"), Setup.Arrival->IsRunning());
	TestEqual(TEXT("No passengers spawned"), Setup.Arrival->GetPassengerCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainCallPassengerGateTest,
	"Metropia.TrainCall.TrainWaitsForWaveAndPassengers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainCallPassengerGateTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;

	// 호출과 동시에 몬스터 열차가 움직이고, 버튼의 열차는 웨이브와 열차 몬스터를 모두 처치해야 온다. (웨이브 먼저)
	{
		FTrainCallSetup Call = CreateTrainCall(Fixture, 1, FVector(20000.f, 0.f, 100.f));
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateExitSpawner();
		Call.Button->WaveSpawner = Spawner;

		TestTrue(TEXT("Call starts"), Call.Button->TryWorldInteract_Implementation(Fixture.Player));
		TestTrue(TEXT("Monster train starts with the call"), Call.Monster.Arrival->IsRunning());
		TestEqual(TEXT("Passenger spawned with the call"), Call.Monster.Arrival->GetPassengerCount(), 1);
		TestTrue(TEXT("Monster train is moving"), IsTrainMoving(Call.Monster.Train));
		TestFalse(TEXT("Button train waits"), IsTrainMoving(Call.CallTrain));

		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		Fixture.AdvanceTime(3.f);
		TestFalse(TEXT("Wave alone does not call the button train"), IsTrainMoving(Call.CallTrain));

		Call.Monster.Arrival->PassengerList[0].Enemy->Destroy();
		Fixture.AdvanceTime(0.5f);
		TestFalse(TEXT("Button train waits for the arrive delay"), IsTrainMoving(Call.CallTrain));
		Fixture.AdvanceTime(2.f);
		TestTrue(TEXT("Button train comes after both are cleared"), IsTrainMoving(Call.CallTrain));
	}

	// 열차 몬스터를 먼저 처치한 경우
	{
		FTrainCallSetup Call = CreateTrainCall(Fixture, 1, FVector(40000.f, 0.f, 100.f));
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateExitSpawner();
		Call.Button->WaveSpawner = Spawner;
		TestTrue(TEXT("Call starts"), Call.Button->TryWorldInteract_Implementation(Fixture.Player));

		Call.Monster.Arrival->PassengerList[0].Enemy->Destroy();
		Fixture.AdvanceTime(3.f);
		TestFalse(TEXT("Passengers alone do not call the button train"), IsTrainMoving(Call.CallTrain));

		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		Fixture.AdvanceTime(2.5f);
		TestTrue(TEXT("Button train comes after both are cleared"), IsTrainMoving(Call.CallTrain));
	}

	// 웨이브가 없으면 열차 몬스터만 처치하면 된다.
	{
		FTrainCallSetup Call = CreateTrainCall(Fixture, 1, FVector(60000.f, 0.f, 100.f));
		TestTrue(TEXT("Call without wave starts"), Call.Button->TryWorldInteract_Implementation(Fixture.Player));
		TestTrue(TEXT("Monster train starts with the call"), Call.Monster.Arrival->IsRunning());
		Fixture.AdvanceTime(3.f);
		TestFalse(TEXT("Button train waits for the passengers"), IsTrainMoving(Call.CallTrain));

		Call.Monster.Arrival->PassengerList[0].Enemy->Destroy();
		Fixture.AdvanceTime(2.5f);
		TestTrue(TEXT("Button train comes after the passengers are cleared"), IsTrainMoving(Call.CallTrain));
	}

	// 열차 몬스터를 처치하지 못해도 PassengerClearTimeout이 지나면 열차를 부른다.
	{
		FTrainCallSetup Call = CreateTrainCall(Fixture, 1, FVector(80000.f, 0.f, 100.f));
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateExitSpawner();
		Call.Button->WaveSpawner = Spawner;
		Call.Button->PassengerClearTimeout = 1.f;
		TestTrue(TEXT("Call starts"), Call.Button->TryWorldInteract_Implementation(Fixture.Player));

		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		Fixture.AdvanceTime(1.5f);
		TestFalse(TEXT("Button train still waits for the arrive delay after the timeout"), IsTrainMoving(Call.CallTrain));
		Fixture.AdvanceTime(2.5f); // 타이머는 만료 시각을 "넘겨야" 실행되므로 정확히 2초가 아닌 여유를 둔다.
		TestTrue(TEXT("Timeout treats passengers as cleared"), IsTrainMoving(Call.CallTrain));
		TestEqual(TEXT("Passenger is still alive"), Call.Monster.Arrival->GetAlivePassengerCount(), 1);
	}

	// 이미 끝난 AutoArrival은 시작할 수 없으므로 열차 몬스터 조건을 건너뛰고 웨이브만 기다린다.
	{
		FTrainCallSetup Call = CreateTrainCall(Fixture, 0, FVector(100000.f, 0.f, 100.f));
		TestTrue(TEXT("Auto arrival runs once"), Call.Monster.Arrival->StartAutoArrival());
		Call.Monster.Train->OnTrainArrived.Broadcast();
		TestFalse(TEXT("Empty auto arrival finishes on arrival"), Call.Monster.Arrival->IsRunning());

		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateExitSpawner();
		Call.Button->WaveSpawner = Spawner;
		TestTrue(TEXT("Call starts"), Call.Button->TryWorldInteract_Implementation(Fixture.Player));
		TestFalse(TEXT("Finished one-shot auto arrival is not restarted"), Call.Monster.Arrival->IsRunning());
		TestFalse(TEXT("Button train waits for the wave"), IsTrainMoving(Call.CallTrain));

		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		Fixture.AdvanceTime(2.5f);
		TestTrue(TEXT("Button train comes after the wave"), IsTrainMoving(Call.CallTrain));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainCallUnusableAutoArrivalTest,
	"Metropia.TrainCall.UnusableAutoArrivalIsIgnored",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainCallUnusableAutoArrivalTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;

	// AutoArrival의 열차가 버튼의 열차와 같거나 비어 있으면 AutoArrival을 무시하고 기존처럼 열차만 부른다.
	for (const bool bSameTrain : { true, false })
	{
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 1, FVector(bSameTrain ? 20000.f : 40000.f, 0.f, 100.f));
		AMetropiaTrainCallButtonActor* Button = CreateTrainCallButton(Fixture, Setup.Train);
		Setup.Arrival->TargetTrain = bSameTrain ? Setup.Train : nullptr;
		Button->AutoArrival = Setup.Arrival;

		TestTrue(TEXT("Call starts"), Button->TryWorldInteract_Implementation(Fixture.Player));
		TestFalse(TEXT("Unusable auto arrival is ignored"), Setup.Arrival->IsRunning());
		TestEqual(TEXT("No passengers spawned"), Setup.Arrival->GetPassengerCount(), 0);
		TestTrue(TEXT("Button train is called immediately"), IsTrainMoving(Setup.Train));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainCallScreenDoorOnArrivalTest,
	"Metropia.TrainCall.ScreenDoorOpensWhenTrainArrives",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainCallScreenDoorOnArrivalTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;

	// bOpenScreenDoorOnArrival이 켜져 있으면 TargetTrain 도착 신호를 받아 스크린도어를 열고, 꺼져 있으면 받지 않는다.
	for (const bool bOnArrival : { true, false })
	{
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 0, FVector(20000.f + (bOnArrival ? 0.f : 20000.f), 0.f, 100.f));
		AMetropiaTrainCallButtonActor* Button = CreateTrainCallButton(Fixture, Setup.Train);
		Button->bOpenScreenDoorOnArrival = bOnArrival;
		AMetropiaEnemySpawnerActor* Spawner = Fixture.CreateExitSpawner();
		Button->WaveSpawner = Spawner;

		TestTrue(TEXT("Call starts"), Button->TryWorldInteract_Implementation(Fixture.Player));
		TestFalse(TEXT("Arrival is not watched before the wave is cleared"), Setup.Train->OnTrainArrived.IsBound());

		Spawner->OnAllSpawnedEnemyDead.Broadcast();
		TestEqual(TEXT("Arrival is watched only in arrival mode"), Setup.Train->OnTrainArrived.IsBound(), bOnArrival);

		Fixture.AdvanceTime(2.5f);
		TestTrue(TEXT("Train is called"), IsTrainMoving(Setup.Train));

		Setup.Train->OnTrainArrived.Broadcast();
		TestFalse(TEXT("Arrival handling runs once"), Setup.Train->OnTrainArrived.IsBound());
	}
	return true;
}


namespace
{
	// 열차 중심에서 소환한 몬스터 한 마리와, 열차 밖 문 앞(+300cm)과 승강장(+900cm)에 둔 하차 경로를 만든다.
	// 테스트 월드에서는 캐릭터 이동 컴포넌트가 돌지 않으므로 몬스터를 웨이포인트로 옮기고 Tick을 직접 호출해 상태 전이만 검증한다.
	FTrainAutoArrivalSetup CreateRouteSetup(FMetropiaEnemySpawnerTestWorld& Fixture, const FVector& Base)
	{
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 1, Base);
		FMetropiaTrainDisembarkRoute Route;
		Route.Waypoints.Add(Fixture.World->SpawnActor<ATargetPoint>(Base + FVector(300.f, 0.f, 0.f), FRotator::ZeroRotator));
		Route.Waypoints.Add(Fixture.World->SpawnActor<ATargetPoint>(Base + FVector(900.f, 0.f, 0.f), FRotator::ZeroRotator));
		Setup.Arrival->DisembarkRoutes.Add(Route);
		Setup.Arrival->DisembarkStartDelay = 0.f;
		Setup.Arrival->ReleaseInterval = 0.f;
		Setup.Arrival->DisembarkTimeout = 0.f;
		Setup.Arrival->RouteSpread = 0.f;
		Setup.Arrival->WalkStuckTimeout = 0.f;
		return Setup;
	}

	// 문 하나의 경로(열차 안 문 앞 -> 문밖)를 Base 기준 상대 위치로 추가한다.
	void AddDoorRoute(FMetropiaEnemySpawnerTestWorld& Fixture, AMetropiaTrainAutoArrivalActor* Arrival, const FVector& Base,
		const FVector& Inside, const FVector& Outside)
	{
		FMetropiaTrainDisembarkRoute Route;
		Route.Waypoints.Add(Fixture.World->SpawnActor<ATargetPoint>(Base + Inside, FRotator::ZeroRotator));
		Route.Waypoints.Add(Fixture.World->SpawnActor<ATargetPoint>(Base + Outside, FRotator::ZeroRotator));
		Arrival->DisembarkRoutes.Add(Route);
	}

	// 몬스터를 바로 한꺼번에 하차시키도록 지연과 간격을 없앤다.
	void MakeImmediateDisembark(AMetropiaTrainAutoArrivalActor* Arrival)
	{
		Arrival->DisembarkStartDelay = 0.f;
		Arrival->ReleaseInterval = 0.f;
		Arrival->DisembarkTimeout = 0.f;
		Arrival->WalkStuckTimeout = 0.f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainAutoArrivalRouteTest,
	"Metropia.TrainAutoArrival.DisembarkRouteWalksThenReleases",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainAutoArrivalRouteTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;

	// 하차 경로가 있으면 BT는 정지한 채 웨이포인트를 순서대로 지나고, 마지막 웨이포인트에서만 BT 추격이 시작된다.
	{
		const FVector Base(1000.f, 0.f, 100.f);
		FTrainAutoArrivalSetup Setup = CreateRouteSetup(Fixture, Base);
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("One passenger"), Arrival->PassengerList.Num(), 1)) return false;
		auto& Passenger = Arrival->PassengerList[0];
		AMetropiaEnemyCharacterBase* Enemy = Passenger.Enemy.Get();
		AMetropiaEnemyAIControllerBase* AI = GetPassengerAI(Enemy);
		if (!TestNotNull(TEXT("Passenger has AI controller"), AI)) return false;

		Setup.Train->OnTrainArrived.Broadcast();
		if (!TestEqual(TEXT("One route is captured on arrival"), Arrival->RouteSets.Num(), 1)) return false;
		TestEqual(TEXT("The route has both waypoints"), Arrival->RouteSets[0].Num(), 2);
		TestEqual(TEXT("Passenger took the only route"), Passenger.RouteIndex, 0);
		TestTrue(TEXT("Passenger starts walking"), Passenger.bWalking);
		TestFalse(TEXT("Walking passenger is not released yet"), Passenger.bReleased);
		TestTrue(TEXT("Chase stays blocked while walking"), Enemy->IsChaseBlocked());
		TestTrue(TEXT("Behavior tree stays paused while walking"), AI->GetBrainComponent() && AI->GetBrainComponent()->IsPaused());
		TestTrue(TEXT("Tick is enabled while someone walks"), Arrival->IsActorTickEnabled());
		TestEqual(TEXT("Walk speed applied"), Enemy->GetCharacterMovement()->MaxWalkSpeed, Arrival->DisembarkWalkSpeed);

		Arrival->Tick(0.1f);
		TestEqual(TEXT("Far from the first waypoint"), Passenger.WaypointIndex, 0);

		Enemy->SetActorLocation(Base + FVector(300.f, 0.f, 0.f));
		Arrival->Tick(0.1f);
		TestEqual(TEXT("First waypoint reached"), Passenger.WaypointIndex, 1);
		TestTrue(TEXT("Still walking after the first waypoint"), Passenger.bWalking && Enemy->IsChaseBlocked());

		Arrival->Tick(0.1f);
		TestEqual(TEXT("Second waypoint is still far"), Passenger.WaypointIndex, 1);

		Enemy->SetActorLocation(Base + FVector(900.f, 0.f, 0.f));
		Arrival->Tick(0.1f);
		TestFalse(TEXT("Walk ends at the last waypoint"), Passenger.bWalking);
		TestTrue(TEXT("Passenger is released at the last waypoint"), Passenger.bReleased);
		TestFalse(TEXT("Chase block is lifted"), Enemy->IsChaseBlocked());
		TestEqual(TEXT("Passenger chases"), Enemy->GetState(), EEnemyState::Chase);
		TestTrue(TEXT("Behavior tree resumes"), AI->GetBrainComponent() && !AI->GetBrainComponent()->IsPaused());
		TestTrue(TEXT("Passenger targets the player"), AI->GetBlackboardComponent()->GetValueAsObject(AI->GetPlayerKeyName()) == Fixture.Player);
		TestFalse(TEXT("Tick is disabled when nobody walks"), Arrival->IsActorTickEnabled());

		// 승강장에 도착했으니 열차 영역 밖이다. 하차 완료로 끝나야 한다.
		Fixture.AdvanceTime(0.3f);
		TestFalse(TEXT("Disembark finishes once the passenger is outside the train"), Arrival->IsRunning());
	}

	// 웨이포인트로 나아가지 못하면 WalkStuckTimeout 뒤에 건너뛰고, 마지막에서 막히면 그 자리에서 해제한다.
	{
		const FVector Base(30000.f, 0.f, 100.f);
		FTrainAutoArrivalSetup Setup = CreateRouteSetup(Fixture, Base);
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
		Arrival->WalkStuckTimeout = 1.f;

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("One passenger"), Arrival->PassengerList.Num(), 1)) return false;
		auto& Passenger = Arrival->PassengerList[0];
		AMetropiaEnemyCharacterBase* Enemy = Passenger.Enemy.Get();
		Setup.Train->OnTrainArrived.Broadcast();

		Arrival->Tick(0.5f); // 첫 틱은 기준 거리만 잡는다.
		Arrival->Tick(0.6f);
		TestEqual(TEXT("Not stuck long enough yet"), Passenger.WaypointIndex, 0);
		Arrival->Tick(0.6f);
		TestEqual(TEXT("Stuck waypoint is skipped"), Passenger.WaypointIndex, 1);
		TestTrue(TEXT("Still walking after the skip"), Passenger.bWalking && Enemy->IsChaseBlocked());

		Arrival->Tick(0.5f);
		Arrival->Tick(0.6f);
		Arrival->Tick(0.6f);
		TestTrue(TEXT("Stuck at the last waypoint releases in place"), Passenger.bReleased && !Passenger.bWalking);
		TestFalse(TEXT("Chase block is lifted"), Enemy->IsChaseBlocked());
	}

	// 시간 초과로 끝나면 걷는 중인 몬스터도 해제한다.
	{
		const FVector Base(60000.f, 0.f, 100.f);
		FTrainAutoArrivalSetup Setup = CreateRouteSetup(Fixture, Base);
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
		Arrival->DisembarkTimeout = 1.f;

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("One passenger"), Arrival->PassengerList.Num(), 1)) return false;
		auto& Passenger = Arrival->PassengerList[0];
		AMetropiaEnemyCharacterBase* Enemy = Passenger.Enemy.Get();
		Setup.Train->OnTrainArrived.Broadcast();
		TestTrue(TEXT("Passenger starts walking"), Passenger.bWalking);

		Fixture.AdvanceTime(1.5f);
		TestFalse(TEXT("Timeout finishes the disembark"), Arrival->IsRunning());
		TestTrue(TEXT("Walking passenger is released by the timeout"), Passenger.bReleased && !Passenger.bWalking);
		TestFalse(TEXT("Chase block is lifted"), Enemy->IsChaseBlocked());
		TestFalse(TEXT("Tick is disabled after the disembark"), Arrival->IsActorTickEnabled());
	}

	// 걷던 몬스터가 사라지면 걷기에서 빠지고 틱이 꺼진다.
	{
		const FVector Base(90000.f, 0.f, 100.f);
		FTrainAutoArrivalSetup Setup = CreateRouteSetup(Fixture, Base);
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("One passenger"), Arrival->PassengerList.Num(), 1)) return false;
		auto& Passenger = Arrival->PassengerList[0];
		Setup.Train->OnTrainArrived.Broadcast();
		TestTrue(TEXT("Passenger starts walking"), Passenger.bWalking);

		Passenger.Enemy->Destroy();
		Arrival->Tick(0.1f);
		TestFalse(TEXT("Destroyed walker leaves the walk"), Passenger.bWalking);
		TestFalse(TEXT("Tick is disabled when nobody walks"), Arrival->IsActorTickEnabled());
	}

	// 문이 여러 개면 몬스터는 자기 위치에서 가장 가까운 문의 경로를 고른다.
	// 승객은 열차 중심(0,0)과 (0,+100)에서 소환된다. 문 A 앞은 (300,-100), 문 B 앞은 (300,+200)이다.
	{
		const FVector Base(120000.f, 0.f, 100.f);
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 2, Base);
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
		MakeImmediateDisembark(Arrival);
		Arrival->RouteSpread = 60.f;
		AddDoorRoute(Fixture, Arrival, Base, FVector(300.f, -100.f, 0.f), FVector(900.f, -100.f, 0.f));
		AddDoorRoute(Fixture, Arrival, Base, FVector(300.f, 200.f, 0.f), FVector(900.f, 200.f, 0.f));

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("Two passengers"), Arrival->PassengerList.Num(), 2)) return false;
		Setup.Train->OnTrainArrived.Broadcast();

		TestEqual(TEXT("Both doors are usable"), Arrival->RouteSets.Num(), 2);
		TestEqual(TEXT("First passenger takes the nearer door A"), Arrival->PassengerList[0].RouteIndex, 0);
		TestEqual(TEXT("Second passenger takes the nearer door B"), Arrival->PassengerList[1].RouteIndex, 1);
		// 각 문의 첫 번째 사용자이므로 둘 다 같은 쪽으로 벌려진다. 문이 달라서 서로 영향을 주지 않는다.
		TestEqual(TEXT("First user of door A is spread to one side"), Arrival->PassengerList[0].SpreadOffset, -60.f);
		TestEqual(TEXT("First user of door B is spread to one side"), Arrival->PassengerList[1].SpreadOffset, -60.f);
	}

	// 같은 문을 고른 몬스터끼리만 순서대로 벌려진다.
	{
		const FVector Base(150000.f, 0.f, 100.f);
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 2, Base);
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
		MakeImmediateDisembark(Arrival);
		Arrival->RouteSpread = 60.f;
		AddDoorRoute(Fixture, Arrival, Base, FVector(300.f, 0.f, 0.f), FVector(900.f, 0.f, 0.f));

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("Two passengers"), Arrival->PassengerList.Num(), 2)) return false;
		Setup.Train->OnTrainArrived.Broadcast();

		TestEqual(TEXT("First passenger uses the only door"), Arrival->PassengerList[0].RouteIndex, 0);
		TestEqual(TEXT("Second passenger uses the only door"), Arrival->PassengerList[1].RouteIndex, 0);
		TestEqual(TEXT("First user is spread to the left"), Arrival->PassengerList[0].SpreadOffset, -60.f);
		TestEqual(TEXT("Second user stays on the line"), Arrival->PassengerList[1].SpreadOffset, 0.f);
	}

	// 유효한 웨이포인트가 없는 경로는 건너뛰고, 남은 경로의 번호로 걷는다.
	{
		const FVector Base(180000.f, 0.f, 100.f);
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 1, Base);
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
		MakeImmediateDisembark(Arrival);

		FMetropiaTrainDisembarkRoute EmptyRoute;
		EmptyRoute.Waypoints.AddDefaulted(); // null 웨이포인트 하나
		Arrival->DisembarkRoutes.Add(FMetropiaTrainDisembarkRoute()); // 웨이포인트가 하나도 없는 경로
		Arrival->DisembarkRoutes.Add(EmptyRoute);                     // null 웨이포인트만 있는 경로
		AddDoorRoute(Fixture, Arrival, Base, FVector(300.f, 0.f, 0.f), FVector(900.f, 0.f, 0.f));

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("One passenger"), Arrival->PassengerList.Num(), 1)) return false;
		Setup.Train->OnTrainArrived.Broadcast();

		TestEqual(TEXT("Only the valid route is kept"), Arrival->RouteSets.Num(), 1);
		TestTrue(TEXT("Passenger walks the valid route"), Arrival->PassengerList[0].bWalking && Arrival->PassengerList[0].RouteIndex == 0);
	}

	// 쓸 수 있는 경로가 하나도 없으면 걷지 않고 바로 해제한다.
	{
		const FVector Base(210000.f, 0.f, 100.f);
		FTrainAutoArrivalSetup Setup = CreateTrainAutoArrival(Fixture, 1, Base);
		AMetropiaTrainAutoArrivalActor* Arrival = Setup.Arrival;
		MakeImmediateDisembark(Arrival);
		Arrival->DisembarkRoutes.Add(FMetropiaTrainDisembarkRoute());

		TestTrue(TEXT("Auto arrival starts"), Arrival->StartAutoArrival());
		if (!TestEqual(TEXT("One passenger"), Arrival->PassengerList.Num(), 1)) return false;
		Setup.Train->OnTrainArrived.Broadcast();

		TestEqual(TEXT("No usable route"), Arrival->RouteSets.Num(), 0);
		TestFalse(TEXT("Passenger does not walk"), Arrival->PassengerList[0].bWalking);
		TestTrue(TEXT("Passenger is released right away"), Arrival->PassengerList[0].bReleased);
		TestFalse(TEXT("Tick stays disabled"), Arrival->IsActorTickEnabled());
	}
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainAreaIgnorePlayerTest,
	"Metropia.TrainArea.IgnorePlayerTriggers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainAreaIgnorePlayerTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;

	// IsPlayerActor는 플레이어가 조종하는 폰만 플레이어로 본다. 테스트 월드에는 게임 모드가 없어 PlayerState가 자동으로 생기지 않으므로 직접 붙인다.
	// 점유 판정은 월드의 플레이어 컨트롤러 목록을 도므로 컨트롤러도 월드에 등록한다.
	APlayerController* Controller = Fixture.World->SpawnActor<APlayerController>();
	Fixture.World->AddController(Controller);
	Controller->PlayerState = Fixture.World->SpawnActor<APlayerState>();
	Controller->Possess(Fixture.Player);
	if (!TestTrue(TEXT("Player pawn is player controlled"), Fixture.Player->IsPlayerControlled())) return false;

	FHitResult Hit;

	// 플래그가 꺼져 있으면 감지하고, 켜면 쌓인 감지 상태와 문 타이머를 지우며, 다시 끄면 지금 안에 있는 플레이어를 반영한다.
	{
		const FVector TrainLocation(1000.f, 0.f, 100.f);
		Fixture.Player->SetActorLocation(TrainLocation); // 열차 점유 볼륨 안
		AMetropiaTrainArea* Train = Fixture.World->SpawnActor<AMetropiaTrainArea>(TrainLocation, FRotator::ZeroRotator);
		TestFalse(TEXT("Detection is on by default"), Train->bIgnorePlayerTriggers);

		Train->OnBackCharacterTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		TestTrue(TEXT("Back entry trigger detects the player"), Train->bInBackEntry);

		Train->Tick(0.f);
		TestTrue(TEXT("Occupancy detects the player"), Train->bInsideTrain);
		TestTrue(TEXT("Boarding timer starts"), Fixture.World->GetTimerManager().IsTimerActive(Train->BackEntryTimer));

		Train->OnFrontCharacterTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		Train->OnBackExitTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		Train->OnFrontExitTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		TestTrue(TEXT("Front entry trigger detects the player"), Train->bInFrontEntry);
		TestTrue(TEXT("Back exit trigger detects the player"), Train->bInBackExit);
		TestTrue(TEXT("Front exit trigger detects the player"), Train->bInFrontExit);

		Train->bInBackExit = false; // 문 타이머 확인을 위해 Exit 상태만 되돌리고 다시 평가한다.
		Train->RefreshDoorTimers();
		TestTrue(TEXT("Boarding timer runs again"), Fixture.World->GetTimerManager().IsTimerActive(Train->BackEntryTimer));

		Train->SetIgnorePlayerTriggers(true);
		TestTrue(TEXT("Flag is on"), Train->bIgnorePlayerTriggers);
		TestFalse(TEXT("Back entry state is cleared"), Train->bInBackEntry);
		TestFalse(TEXT("Back exit state is cleared"), Train->bInBackExit);
		TestFalse(TEXT("Front entry state is cleared"), Train->bInFrontEntry);
		TestFalse(TEXT("Front exit state is cleared"), Train->bInFrontExit);
		TestFalse(TEXT("Occupancy is cleared"), Train->bInsideTrain);
		TestFalse(TEXT("Pending boarding timer is cancelled"), Fixture.World->GetTimerManager().IsTimerActive(Train->BackEntryTimer));

		Train->OnBackCharacterTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		Train->OnFrontCharacterTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		Train->OnBackExitTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		Train->OnFrontExitTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		Train->Tick(0.f);
		TestFalse(TEXT("Ignored back entry"), Train->bInBackEntry);
		TestFalse(TEXT("Ignored front entry"), Train->bInFrontEntry);
		TestFalse(TEXT("Ignored back exit"), Train->bInBackExit);
		TestFalse(TEXT("Ignored front exit"), Train->bInFrontExit);
		TestFalse(TEXT("Ignored occupancy"), Train->bInsideTrain);
		TestFalse(TEXT("No boarding timer while ignoring"), Fixture.World->GetTimerManager().IsTimerActive(Train->BackEntryTimer));

		Train->SetIgnorePlayerTriggers(false);
		TestFalse(TEXT("Flag is off again"), Train->bIgnorePlayerTriggers);
		TestTrue(TEXT("Player already inside is picked up again"), Train->bInsideTrain);
	}

	// 처음부터 플래그가 켜져 있는 열차는 플레이어가 지나가도 아무 상태도 바뀌지 않는다.
	{
		const FVector TrainLocation(50000.f, 0.f, 100.f);
		Fixture.Player->SetActorLocation(TrainLocation);
		AMetropiaTrainArea* Train = Fixture.World->SpawnActor<AMetropiaTrainArea>(TrainLocation, FRotator::ZeroRotator);
		Train->bIgnorePlayerTriggers = true;

		Train->OnBackCharacterTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		Train->OnFrontCharacterTriggerBeginOverlap(nullptr, Fixture.Player, nullptr, 0, false, Hit);
		Train->Tick(0.f);
		TestFalse(TEXT("Initially ignored back entry"), Train->bInBackEntry);
		TestFalse(TEXT("Initially ignored front entry"), Train->bInFrontEntry);
		TestFalse(TEXT("Initially ignored occupancy"), Train->bInsideTrain);
		TestFalse(TEXT("Initially no boarding timer"), Fixture.World->GetTimerManager().IsTimerActive(Train->BackEntryTimer));
		TestFalse(TEXT("Initially no alighting timer"), Fixture.World->GetTimerManager().IsTimerActive(Train->FrontEntryTimer));
	}
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainAreaCarryPassengerTest,
	"Metropia.TrainArea.CarryPassengers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTrainAreaCarryPassengerTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;

	APlayerController* Controller = Fixture.World->SpawnActor<APlayerController>();
	Fixture.World->AddController(Controller);
	Controller->PlayerState = Fixture.World->SpawnActor<APlayerState>();
	Controller->Possess(Fixture.Player);
	if (!TestTrue(TEXT("Player pawn is player controlled"), Fixture.Player->IsPlayerControlled())) return false;

	const FVector Step(400.f, 0.f, 0.f);

	// 열차 안(점유 볼륨 안)에 있는 플레이어는 열차와 같은 이동량만큼 함께 옮겨진다.
	{
		const FVector TrainLocation(1000.f, 0.f, 100.f);
		Fixture.Player->SetActorLocation(TrainLocation);
		AMetropiaTrainArea* Train = Fixture.World->SpawnActor<AMetropiaTrainArea>(TrainLocation, FRotator::ZeroRotator);

		Train->MoveWithPassengers(TrainLocation + Step);
		TestTrue(TEXT("Train moves"), Train->GetActorLocation().Equals(TrainLocation + Step, 0.1f));
		TestTrue(TEXT("Passenger inside is carried by the same delta"), Fixture.Player->GetActorLocation().Equals(TrainLocation + Step, 0.1f));
	}

	// 열차 밖에 있는 플레이어는 옮기지 않는다.
	{
		const FVector TrainLocation(50000.f, 0.f, 100.f);
		const FVector PlayerLocation(0.f, 0.f, 100.f);
		Fixture.Player->SetActorLocation(PlayerLocation);
		AMetropiaTrainArea* Train = Fixture.World->SpawnActor<AMetropiaTrainArea>(TrainLocation, FRotator::ZeroRotator);

		Train->MoveWithPassengers(TrainLocation + Step);
		TestTrue(TEXT("Train moves"), Train->GetActorLocation().Equals(TrainLocation + Step, 0.1f));
		TestTrue(TEXT("Passenger outside stays"), Fixture.Player->GetActorLocation().Equals(PlayerLocation, 0.1f));
	}

	// bCarryPassengers를 끄면 안에 있어도 옮기지 않는다.
	{
		const FVector TrainLocation(100000.f, 0.f, 100.f);
		Fixture.Player->SetActorLocation(TrainLocation);
		AMetropiaTrainArea* Train = Fixture.World->SpawnActor<AMetropiaTrainArea>(TrainLocation, FRotator::ZeroRotator);
		Train->bCarryPassengers = false;

		Train->MoveWithPassengers(TrainLocation + Step);
		TestTrue(TEXT("Passenger stays when carrying is off"), Fixture.Player->GetActorLocation().Equals(TrainLocation, 0.1f));
	}

	// 열차 바닥에 Base로 걸린 플레이어는 같이 옮긴 뒤 이동 컴포넌트가 Base 이동량을 한 번 더 적용하지 않는다.
	{
		const FVector TrainLocation(150000.f, 0.f, 100.f);
		Fixture.Player->SetActorLocation(TrainLocation);
		AMetropiaTrainArea* Train = Fixture.World->SpawnActor<AMetropiaTrainArea>(TrainLocation, FRotator::ZeroRotator);
		UCharacterMovementComponent* Movement = Fixture.Player->GetCharacterMovement();
		if (!TestNotNull(TEXT("Player has movement"), Movement)) return false;
		Fixture.Player->SetBase(Train->GetWalkableCollider());
		if (!TestTrue(TEXT("Player is based on the train floor"), Fixture.Player->GetMovementBase() == Train->GetWalkableCollider())) return false;

		Train->MoveWithPassengers(TrainLocation + Step);
		Movement->UpdateBasedMovement(0.016f);
		TestTrue(TEXT("Based movement is not applied twice"), Fixture.Player->GetActorLocation().Equals(TrainLocation + Step, 0.1f));
	}
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCorridorBaseAttachmentTest,
	"Metropia.TrainArea.CorridorAttachment",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCorridorBaseAttachmentTest::RunTest(const FString& Parameters)
{
	FMetropiaEnemySpawnerTestWorld Fixture;
	FHitResult Hit;

	// 캐릭터가 아닌 액터는 점유 볼륨에 들어오면 붙고, 벗어나면 떨어지며 월드 위치는 그대로다.
	{
		AMetropiaCorridorBase* Corridor = Fixture.World->SpawnActor<AMetropiaCorridorBase>(FVector(1000.f, 0.f, 100.f), FRotator::ZeroRotator);
		ATargetPoint* Prop = Fixture.World->SpawnActor<ATargetPoint>(FVector(5000.f, 0.f, 100.f), FRotator::ZeroRotator);

		Corridor->OnActorTriggerBeginOverlap(nullptr, Prop, nullptr, 0, false, Hit);
		TestTrue(TEXT("Prop is attached on begin"), Prop->GetAttachParentActor() == Corridor);
		TestTrue(TEXT("Prop is tracked as overlapping"), Corridor->GetOverlappingCharacterCount() == 1);

		Corridor->OnActorTriggerBeginOverlap(nullptr, Prop, nullptr, 0, false, Hit); // 같은 액터의 다른 컴포넌트가 겹친 경우
		TestTrue(TEXT("Second component overlap does not duplicate"), Corridor->GetOverlappingCharacterCount() == 1);

		Corridor->SetActorLocation(FVector(3000.f, 0.f, 100.f));
		const FVector PropLocationBeforeEnd = Prop->GetActorLocation();
		Corridor->OnActorTriggerEndOverlap(nullptr, Prop, nullptr, 0);
		TestTrue(TEXT("Prop is detached on end"), Prop->GetAttachParentActor() == nullptr);
		TestTrue(TEXT("Detach keeps the world location"), Prop->GetActorLocation().Equals(PropLocationBeforeEnd, 0.1f));
		TestEqual(TEXT("Prop is no longer tracked"), Corridor->GetOverlappingCharacterCount(), 0);
	}

	// 이미 이 복도의 자식인 액터(BP_Train 아래 창문 등)는 들어와도 다시 붙이지 않고, 나가도 떼지 않는다.
	{
		AMetropiaCorridorBase* Corridor = Fixture.World->SpawnActor<AMetropiaCorridorBase>(FVector(20000.f, 0.f, 100.f), FRotator::ZeroRotator);
		ATargetPoint* Child = Fixture.World->SpawnActor<ATargetPoint>(FVector(20000.f, 0.f, 100.f), FRotator::ZeroRotator);
		Child->AttachToActor(Corridor, FAttachmentTransformRules::KeepWorldTransform);

		Corridor->OnActorTriggerBeginOverlap(nullptr, Child, nullptr, 0, false, Hit);
		Corridor->OnActorTriggerEndOverlap(nullptr, Child, nullptr, 0);
		TestTrue(TEXT("Original child stays attached"), Child->GetAttachParentActor() == Corridor);
	}

	// 복도가 붙인 것이 아니라 다른 곳이 부모를 바꾼 액터는 건드리지 않는다.
	{
		AMetropiaCorridorBase* Corridor = Fixture.World->SpawnActor<AMetropiaCorridorBase>(FVector(40000.f, 0.f, 100.f), FRotator::ZeroRotator);
		AMetropiaCorridorBase* OtherParent = Fixture.World->SpawnActor<AMetropiaCorridorBase>(FVector(45000.f, 0.f, 100.f), FRotator::ZeroRotator);
		ATargetPoint* Prop = Fixture.World->SpawnActor<ATargetPoint>(FVector(60000.f, 0.f, 100.f), FRotator::ZeroRotator);

		Corridor->OnActorTriggerBeginOverlap(nullptr, Prop, nullptr, 0, false, Hit);
		Prop->AttachToActor(OtherParent, FAttachmentTransformRules::KeepWorldTransform); // 예: 다른 열차나 플레이어가 집음
		Corridor->OnActorTriggerEndOverlap(nullptr, Prop, nullptr, 0);
		TestTrue(TEXT("Actor re-parented elsewhere is left alone"), Prop->GetAttachParentActor() == OtherParent);
	}
	return true;
}

#endif
