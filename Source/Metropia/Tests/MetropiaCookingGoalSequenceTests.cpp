#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/BlockingVolume.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "MovieScenePossessable.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Tracks/MovieSceneMaterialTrack.h"
#include "Sections/MovieSceneComponentMaterialParameterSection.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"

// 연출 대기 목록과 종료 후 상태를 검증하기 위해 테스트에서만 비공개 멤버에 접근한다.
#define private public
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#undef private

namespace MetropiaCookingGoalSequenceTests
{
struct FSession
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine);
	UWorld* World = nullptr;
	AMeropiaCookingGameMode* Mode = nullptr;
	UMetropiaGameProgressSubsystem* Progress = nullptr;
	AMetropiaCookingCustomerSpawner* Spawner = nullptr;

	FSession()
	{
		Instance->InitializeStandalone();
		World = Instance->GetWorld();
		World->GetWorldSettings()->DefaultGameMode = AMeropiaCookingGameMode::StaticClass();
		World->SetGameMode(FURL());
		Mode = World->GetAuthGameMode<AMeropiaCookingGameMode>();
		Progress = Instance->GetSubsystem<UMetropiaGameProgressSubsystem>();
		Spawner = World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	}

	~FSession()
	{
		while (Spawner->ActiveExitSequencePlayer)
		{
			Spawner->ActiveExitSequencePlayer->Stop();
		}
		Instance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	void Reenter()
	{
		World->DestroyWorld(false);
		World = UWorld::CreateWorld(EWorldType::Game, false);
		World->SetGameInstance(Instance);
		Instance->GetWorldContext()->SetCurrentWorld(World);
		World->GetWorldSettings()->DefaultGameMode = AMeropiaCookingGameMode::StaticClass();
		World->SetGameMode(FURL());
		Mode = World->GetAuthGameMode<AMeropiaCookingGameMode>();
		Spawner = World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	}

	ABlockingVolume* AttachGoalBlocker()
	{
		ABlockingVolume* Blocker = World->SpawnActor<ABlockingVolume>();
		Spawner->GoalBlockingActor = Blocker;
		Spawner->ProcessEvent(Spawner->FindFunctionChecked(TEXT("RestoreGoalProgress")), nullptr);
		return Blocker;
	}

	void Exit(bool bCompleted, int32 Money)
	{
		struct FExitParameters
		{
			bool bGameCompleted;
			int32 TotalMoney;
		} Parameters{bCompleted, Money};
		Spawner->ProcessEvent(Spawner->FindFunctionChecked(TEXT("HandleResultExit")), &Parameters);
	}

	ALevelSequenceActor* MakeSequence()
	{
		ULevelSequence* Sequence = NewObject<ULevelSequence>(World);
		Sequence->Initialize();
		Sequence->GetMovieScene()->SetPlaybackRange(0, 30);
		ALevelSequenceActor* Actor = nullptr;
		ULevelSequencePlayer::CreateLevelSequencePlayer(World, Sequence, FMovieSceneSequencePlaybackSettings(), Actor);
		return Actor;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAdditionalGoalThresholdTest,
	"Metropia.Cooking.GoalSequence.ThresholdAndMissingSequence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAdditionalGoalThresholdTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	TestEqual(TEXT("Completion default"), Session.Mode->GetCompletionTargetMoney(), 150000);
	TestEqual(TEXT("Additional default"), Session.Mode->GetAdditionalTargetMoney(), 80000);
	Session.Exit(false, 79999);
	TestFalse(TEXT("Below threshold is not processed"), Session.Progress->IsAdditionalGoalProcessed());
	Session.Progress->SetMoney(80000);
	Session.Exit(false, 80000);
	TestTrue(TEXT("Exact threshold waits for interaction"), Session.Spawner->IsAdditionalGoalPending());
	TestFalse(TEXT("Pending goal is not processed"), Session.Progress->IsAdditionalGoalProcessed());
	Session.Spawner->StartPendingGoalSequences();
	TestTrue(TEXT("Exact threshold processes missing sequence without locking"), Session.Progress->IsAdditionalGoalProcessed());
	TestFalse(TEXT("No sequence lock remains"), Session.Spawner->bExitSequencePlaying);
	TestEqual(TEXT("Additional goal charges its target money"), Session.Progress->GetMoney(), 0);
	Session.Progress->ResetProgress();
	TestFalse(TEXT("New game resets additional goal"), Session.Progress->IsAdditionalGoalProcessed());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAdditionalGoalOrderTest,
	"Metropia.Cooking.GoalSequence.AdditionalSkipsRoundEndAndNoRepeat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAdditionalGoalOrderTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	ABlockingVolume* Blocker = Session.AttachGoalBlocker();
	Session.Spawner->AdditionalGoalSequenceActor = Session.MakeSequence();
	Session.Spawner->RoundEndSequenceActor = Session.MakeSequence();
	ULevelSequencePlayer* Additional = Session.Spawner->AdditionalGoalSequenceActor->GetSequencePlayer();
	ULevelSequencePlayer* RoundEnd = Session.Spawner->RoundEndSequenceActor->GetSequencePlayer();
	Session.Exit(false, 80000);
	TestFalse(TEXT("Additional waits for interaction"), Additional->IsPlaying());
	TestTrue(TEXT("Additional pending blocks elevator"), Blocker->GetActorEnableCollision());
	Session.Spawner->StartSpawning();
	TestFalse(TEXT("Pending goal blocks business"), Session.Spawner->bRoundActive);
	TestTrue(TEXT("Spawner interaction starts additional goal"), Session.Spawner->TryWorldInteract_Implementation(Session.Spawner));
	TestTrue(TEXT("Additional plays first"), Additional->IsPlaying());
	TestTrue(TEXT("Additional playback keeps elevator blocked"), Blocker->GetActorEnableCollision());
	TestFalse(TEXT("Round end waits"), RoundEnd->IsPlaying());
	TestFalse(TEXT("Goal waits for playback end"), Session.Progress->IsAdditionalGoalProcessed());
	Session.Spawner->StartSpawning();
	TestFalse(TEXT("Playback blocks business"), Session.Spawner->bRoundActive);
	Additional->Stop();
	TestTrue(TEXT("Goal is processed on stop"), Session.Progress->IsAdditionalGoalProcessed());
	TestFalse(TEXT("Additional goal skips round end"), RoundEnd->IsPlaying());
	TestFalse(TEXT("Queue releases lock"), Session.Spawner->bExitSequencePlaying);
	TestFalse(TEXT("Additional end releases elevator"), Blocker->GetActorEnableCollision());
	Session.Spawner->ProcessEvent(Session.Spawner->FindFunctionChecked(TEXT("HandleExitSequenceFinished")), nullptr);
	TestFalse(TEXT("Duplicate finish does nothing"), Session.Spawner->bExitSequencePlaying);
	Session.Exit(false, 90000);
	TestFalse(TEXT("Additional does not repeat"), Additional->IsPlaying());
	TestTrue(TEXT("Repeat business plays round end"), RoundEnd->IsPlaying());
	RoundEnd->Stop();
	// 스포너를 다시 만들어도 게임 인스턴스의 처리 기록을 유지한다.
	Session.Spawner->Destroy();
	Session.Spawner = Session.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	Session.Spawner->AdditionalGoalSequenceActor = Session.MakeSequence();
	Session.Exit(false, 90000);
	TestFalse(TEXT("Recreated spawner does not repeat goal"), Session.Spawner->AdditionalGoalSequenceActor->GetSequencePlayer()->IsPlaying());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaSimultaneousGoalOrderTest,
	"Metropia.Cooking.GoalSequence.SimultaneousGoalsDeferResetUntilSuccessEnds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaSimultaneousGoalOrderTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	ABlockingVolume* Blocker = Session.AttachGoalBlocker();
	Session.Spawner->AdditionalGoalSequenceActor = Session.MakeSequence();
	Session.Spawner->GameSuccessSequenceActor = Session.MakeSequence();
	ULevelSequencePlayer* Additional = Session.Spawner->AdditionalGoalSequenceActor->GetSequencePlayer();
	ULevelSequencePlayer* Success = Session.Spawner->GameSuccessSequenceActor->GetSequencePlayer();
	// 벽 교체 비용이 차감된 뒤에도 완료 목표를 넘어야 하므로 두 금액의 합이 필요하다.
	const int32 CombinedMoney = Session.Mode->GetCompletionTargetMoney() + Session.Mode->GetAdditionalTargetMoney();
	Session.Progress->SetMoney(CombinedMoney);
	TestTrue(TEXT("Game completion confirmed"), Session.Mode->TryCompleteGameAfterBusiness());
	Session.Exit(true, CombinedMoney);
	TestTrue(TEXT("Simultaneous pending blocks elevator"), Blocker->GetActorEnableCollision());
	TestFalse(TEXT("Exit waits for interaction"), Additional->IsPlaying());
	Session.Spawner->StartGameClearSequence();
	TestTrue(TEXT("Additional precedes success"), Additional->IsPlaying());
	TestFalse(TEXT("Success waits"), Success->IsPlaying());
	Session.Spawner->StartGameClearSequence();
	TestEqual(TEXT("Duplicate start does not append"), Session.Spawner->PendingExitSequenceSteps.Num(), 1);
	Additional->Stop();
	TestTrue(TEXT("Success begins after additional"), Success->IsPlaying());
	TestTrue(TEXT("Elevator stays blocked between goal sequences"), Blocker->GetActorEnableCollision());
	TestEqual(TEXT("Additional goal cost is charged before success"), Session.Progress->GetMoney(), CombinedMoney - 80000);
	TestTrue(TEXT("Money left after the charge still meets the completion target"),
		Session.Progress->GetMoney() >= Session.Mode->GetCompletionTargetMoney());
	TestTrue(TEXT("Completion remains pending"), Session.Spawner->IsGameClearPending());
	Success->Stop();
	TestEqual(TEXT("Money resets after success"), Session.Progress->GetMoney(), 0);
	TestFalse(TEXT("Pending released"), Session.Spawner->IsGameClearPending());
	TestFalse(TEXT("Final success releases elevator"), Blocker->GetActorEnableCollision());
	TestFalse(TEXT("Additional goal resets for next game"), Session.Progress->IsAdditionalGoalProcessed());
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCompletionUsesPostChargeMoneyTest,
	"Metropia.Cooking.GoalSequence.CompletionJudgedAfterAdditionalGoalCharge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCompletionUsesPostChargeMoneyTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	const int32 Completion = Session.Mode->GetCompletionTargetMoney();
	const int32 Cost = Session.Mode->GetAdditionalTargetMoney();

	// 벽 교체가 아직 처리되지 않았으면 차감 뒤 잔액이 완료 목표를 넘어야 한다.
	Session.Progress->SetMoney(Completion);
	TestFalse(TEXT("Completion target alone is short once the wall cost is deducted"),
		Session.Mode->TryCompleteGameAfterBusiness());
	Session.Progress->SetMoney(Completion + Cost - 1);
	TestFalse(TEXT("One below target plus cost does not complete"), Session.Mode->TryCompleteGameAfterBusiness());
	TestFalse(TEXT("Rejected completion leaves the game uncompleted"), Session.Progress->IsGameCompleted());

	// 이미 대기 중이어도 돈을 써서 비용 미만이 되면 완료되지 않는다.
	Session.Progress->MarkAdditionalGoalPending();
	Session.Progress->SetMoney(Completion);
	TestFalse(TEXT("Pending wall cost is still deducted"), Session.Mode->TryCompleteGameAfterBusiness());

	// 벽 교체가 이미 처리됐다면 소지금에 차감이 반영되어 있으므로 목표액 그대로 판정한다.
	Session.Progress->MarkAdditionalGoalProcessed();
	Session.Progress->SetMoney(Completion);
	TestTrue(TEXT("After the wall is replaced the plain target completes"), Session.Mode->TryCompleteGameAfterBusiness());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAdditionalGoalPendingPersistenceTest,
	"Metropia.Cooking.GoalSequence.PendingSurvivesReentryAndSpending",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAdditionalGoalPendingPersistenceTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	Session.Exit(false, 80000);
	TestTrue(TEXT("Pending state is stored in game instance"), Session.Progress->IsAdditionalGoalPending());
	Session.Progress->SetMoney(100);
	Session.Reenter();
	ABlockingVolume* Blocker = Session.AttachGoalBlocker();
	TestTrue(TEXT("Reentry restores elevator blocking"), Blocker->GetActorEnableCollision());
	Session.Spawner->AdditionalGoalSequenceActor = Session.MakeSequence();
	Session.Spawner->ProcessEvent(Session.Spawner->FindFunctionChecked(TEXT("RestoreGoalProgress")), nullptr);
	TestTrue(TEXT("Reentry restores pending despite spending"), Session.Spawner->IsAdditionalGoalPending());
	Session.Spawner->StartSpawning();
	TestFalse(TEXT("Restored pending blocks business"), Session.Spawner->bRoundActive);
	TestTrue(TEXT("Restored pending starts by interaction"), Session.Spawner->TryWorldInteract_Implementation(Session.Spawner));
	Session.Spawner->AdditionalGoalSequenceActor->GetSequencePlayer()->Stop();
	TestFalse(TEXT("Processing clears persisted pending"), Session.Progress->IsAdditionalGoalPending());
	TestTrue(TEXT("Processing records completion"), Session.Progress->IsAdditionalGoalProcessed());
	Session.Progress->ResetProgress();
	TestFalse(TEXT("New game clears pending"), Session.Progress->IsAdditionalGoalPending());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAdditionalGoalChargeOnceTest,
	"Metropia.Cooking.GoalSequence.ChargesAdditionalTargetOnlyOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAdditionalGoalChargeOnceTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	Session.Spawner->AdditionalGoalSequenceActor = Session.MakeSequence();
	ULevelSequencePlayer* Additional = Session.Spawner->AdditionalGoalSequenceActor->GetSequencePlayer();
	int32 MoneyChangeCount = 0;
	Session.Progress->OnMoneyChanged.AddLambda([&MoneyChangeCount]() { ++MoneyChangeCount; });

	Session.Progress->SetMoney(100000);
	MoneyChangeCount = 0;
	Session.Exit(false, 100000);
	Session.Spawner->StartPendingGoalSequences();
	TestEqual(TEXT("Money is kept while the sequence plays"), Session.Progress->GetMoney(), 100000);
	Additional->Stop();
	TestEqual(TEXT("Wall change charges the additional target"), Session.Progress->GetMoney(), 100000 - 80000);
	TestEqual(TEXT("Charge notifies money change once"), MoneyChangeCount, 1);

	// 처리 후 다시 영업을 마쳐도, 레벨에 다시 들어와 외관을 복원해도 다시 차감하지 않는다.
	Session.Progress->SetMoney(90000);
	Session.Exit(false, 90000);
	TestEqual(TEXT("Repeat business does not charge again"), Session.Progress->GetMoney(), 90000);
	Session.Reenter();
	Session.Spawner->AdditionalGoalSequenceActor = Session.MakeSequence();
	Session.Spawner->ProcessEvent(Session.Spawner->FindFunctionChecked(TEXT("RestoreGoalProgress")), nullptr);
	TestEqual(TEXT("Reentry restore does not charge"), Session.Progress->GetMoney(), 90000);

	// 새 게임에서는 다시 한 번 차감된다.
	Session.Progress->ResetProgress();
	Session.Progress->SetMoney(80000);
	Session.Exit(false, 80000);
	Session.Spawner->StartPendingGoalSequences();
	Session.Spawner->AdditionalGoalSequenceActor->GetSequencePlayer()->Stop();
	TestEqual(TEXT("New game charges once more"), Session.Progress->GetMoney(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAdditionalGoalChargeClampTest,
	"Metropia.Cooking.GoalSequence.ChargeClampsToZeroWhenMoneySpentWhilePending",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAdditionalGoalChargeClampTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	Session.Progress->SetMoney(79999);
	Session.Exit(false, 79999);
	TestFalse(TEXT("Below threshold does not become pending"), Session.Spawner->IsAdditionalGoalPending());
	TestEqual(TEXT("Below threshold charges nothing"), Session.Progress->GetMoney(), 79999);

	Session.Exit(false, 80000);
	TestTrue(TEXT("Threshold makes the goal pending"), Session.Spawner->IsAdditionalGoalPending());
	Session.Progress->SetMoney(100);
	Session.Spawner->StartPendingGoalSequences();
	TestTrue(TEXT("Goal is still processed"), Session.Progress->IsAdditionalGoalProcessed());
	TestEqual(TEXT("Shortfall clamps money to zero"), Session.Progress->GetMoney(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaAdditionalGoalAppearanceTest,
	"Metropia.Cooking.GoalSequence.MaterialColorRestoresOnReentryAndNewGame",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAdditionalGoalAppearanceTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	AStaticMeshActor* Wall = Session.World->SpawnActor<AStaticMeshActor>();
	UStaticMeshComponent* Mesh = Wall->GetStaticMeshComponent();
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	UMaterial* Base = NewObject<UMaterial>(Session.World);
	UMaterialExpressionVectorParameter* Color = NewObject<UMaterialExpressionVectorParameter>(Base);
	Color->ParameterName = TEXT("GoalColor");
	Color->DefaultValue = FLinearColor::White;
	Base->GetExpressionCollection().AddExpression(Color);
	Base->UpdateCachedExpressionData();
	Mesh->SetMaterial(0, Base);
	Session.Spawner->AdditionalGoalSequenceActor = Session.MakeSequence();
	ULevelSequence* Sequence = Session.Spawner->AdditionalGoalSequenceActor->GetSequence();
	const FGuid ActorBinding = Sequence->GetMovieScene()->AddPossessable(TEXT("WallActor"), Wall->GetClass());
	Sequence->BindPossessableObject(ActorBinding, *Wall, Session.World);
	const FGuid Binding = Sequence->GetMovieScene()->AddPossessable(TEXT("Wall"), Mesh->GetClass());
	Sequence->GetMovieScene()->FindPossessable(Binding)->SetParent(ActorBinding);
	Sequence->BindPossessableObject(Binding, *Mesh, Wall);
	UMovieSceneComponentMaterialTrack* Track = Sequence->GetMovieScene()->AddTrack<UMovieSceneComponentMaterialTrack>(Binding);
	FComponentMaterialInfo Info;
	Info.MaterialSlotIndex = 0;
	Info.MaterialType = EComponentMaterialType::IndexedMaterial;
	Track->SetMaterialInfo(Info);
	UMovieSceneComponentMaterialParameterSection* Section = CastChecked<UMovieSceneComponentMaterialParameterSection>(Track->CreateNewSection());
	Track->AddSection(*Section);
	Section->SetRange(TRange<FFrameNumber>::All());
	Section->AddColorParameterKey(FMaterialParameterInfo(TEXT("GoalColor")), 0, FLinearColor::White, FString(), FString());
	Section->AddColorParameterKey(FMaterialParameterInfo(TEXT("GoalColor")), 29, FLinearColor::Red, FString(), FString());
	Session.Exit(false, 80000);
	TestTrue(TEXT("Waiting keeps original material"), Mesh->GetMaterial(0) == Base);
	Session.Spawner->StartPendingGoalSequences();
	TestTrue(TEXT("Material track keeps state"), Section->GetCompletionMode() == EMovieSceneCompletionMode::KeepState);
	Session.Spawner->AdditionalGoalSequenceActor->GetSequencePlayer()->Stop();
	UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
	TestNotNull(TEXT("Completion applies dynamic material"), Dynamic);
	if (Dynamic)
	{
		TestTrue(TEXT("Completion applies final color"), Dynamic->K2_GetVectorParameterValue(TEXT("GoalColor")).Equals(FLinearColor::Red));
	}
	// 새 레벨의 기본 메시 상태를 재현하고 완료 기록으로 색상을 복원한다.
	Mesh->SetMaterial(0, Base);
	Session.Spawner->OriginalGoalMaterials.Reset();
	Session.Spawner->ProcessEvent(Session.Spawner->FindFunctionChecked(TEXT("RestoreGoalProgress")), nullptr);
	Dynamic = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
	TestTrue(TEXT("Reentry reapplies final color"), Dynamic && Dynamic->K2_GetVectorParameterValue(TEXT("GoalColor")).Equals(FLinearColor::Red));
	TestFalse(TEXT("Reentry does not replay sequence"), Session.Spawner->AdditionalGoalSequenceActor->GetSequencePlayer()->IsPlaying());
	// 실제 시작 경로와 동일한 초기화 알림을 연결한다.
	Session.Progress->OnProgressReset.AddLambda([&Session]()
	{
		Session.Spawner->ProcessEvent(Session.Spawner->FindFunctionChecked(TEXT("HandleProgressReset")), nullptr);
	});
	Session.Progress->ResetProgress();
	TestTrue(TEXT("New game restores original material"), Mesh->GetMaterial(0) == Base);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaGoalBlockingLifecycleTest,
	"Metropia.Cooking.GoalSequence.ElevatorBlockingNormalExitResetAndMissingSequence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaGoalBlockingLifecycleTest::RunTest(const FString& Parameters)
{
	MetropiaCookingGoalSequenceTests::FSession Session;
	ABlockingVolume* Blocker = Session.AttachGoalBlocker();
	TestFalse(TEXT("Initial state disables configured wall"), Blocker->GetActorEnableCollision());
	Session.Spawner->RoundEndSequenceActor = Session.MakeSequence();
	Session.Exit(false, 79999);
	TestFalse(TEXT("Normal round end does not block elevator"), Blocker->GetActorEnableCollision());
	Session.Spawner->RoundEndSequenceActor->GetSequencePlayer()->Stop();
	Session.Exit(false, 80000);
	TestTrue(TEXT("Goal pending blocks elevator"), Blocker->GetActorEnableCollision());
	Session.Progress->OnProgressReset.AddLambda([&Session]()
	{
		Session.Spawner->ProcessEvent(Session.Spawner->FindFunctionChecked(TEXT("HandleProgressReset")), nullptr);
	});
	Session.Progress->ResetProgress();
	TestFalse(TEXT("New game releases pending wall"), Blocker->GetActorEnableCollision());
	Session.Progress->MarkAdditionalGoalProcessed();
	Session.Exit(true, 150000);
	TestTrue(TEXT("Game success alone blocks elevator"), Blocker->GetActorEnableCollision());
	Session.Spawner->StartGameClearSequence();
	TestFalse(TEXT("Missing success sequence releases wall"), Blocker->GetActorEnableCollision());
	Session.Exit(false, 80000);
	Session.Spawner->StartPendingGoalSequences();
	TestFalse(TEXT("Missing additional sequence releases wall"), Blocker->GetActorEnableCollision());
	// 참조가 없는 레벨에서도 목표 후처리가 정상적으로 끝나야 한다.
	Session.Spawner->GoalBlockingActor = nullptr;
	Session.Exit(true, 150000);
	Session.Spawner->StartGameClearSequence();
	TestFalse(TEXT("Missing wall does not prevent completion"), Session.Spawner->IsGameClearPending());
	return true;
}

#endif
