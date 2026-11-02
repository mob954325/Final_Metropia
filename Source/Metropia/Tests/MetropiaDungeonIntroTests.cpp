#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/WorldSettings.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "TimerManager.h"

// 연출 진행 상태와 보드 타이머 핸들을 검증하기 위해 테스트에서만 비공개 데이터 멤버에 접근한다.
// 비공개 함수는 링크 오류를 피하려고 ProcessEvent로만 부른다.
#define private public
#include "Metropia/Game/Dungeon/MetropiaDungeonGameMode.h"
#undef private

namespace MetropiaDungeonIntroTests
{
const FName IntroTag(TEXT("IntroSequence"));
const FName PlayerBindingName(TEXT("Player"));

struct FSession
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine);
	UWorld* World = nullptr;
	AMetropiaDungeonGameMode* Mode = nullptr;

	FSession()
	{
		Instance->InitializeStandalone();
		World = Instance->GetWorld();
		World->GetWorldSettings()->DefaultGameMode = AMetropiaDungeonGameMode::StaticClass();
		World->SetGameMode(FURL());
		Mode = World->GetAuthGameMode<AMetropiaDungeonGameMode>();
	}

	~FSession()
	{
		Instance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	bool IsBoardTimerActive() const
	{
		return World->GetTimerManager().IsTimerActive(Mode->BoardTimerHandle);
	}

	void CallBeginIntro() const
	{
		Mode->ProcessEvent(Mode->FindFunctionChecked(TEXT("BeginIntro")), nullptr);
	}

	void CallIntroFinished() const
	{
		Mode->ProcessEvent(Mode->FindFunctionChecked(TEXT("HandleIntroSequenceFinished")), nullptr);
	}

	// 태그가 붙은 시퀀스 액터를 만든다. bWithPlayerBinding이면 Player 이름의 바인딩을 추가한다.
	ALevelSequenceActor* MakeIntroSequence(bool bWithPlayerBinding)
	{
		ULevelSequence* Sequence = NewObject<ULevelSequence>(World);
		Sequence->Initialize();
		Sequence->GetMovieScene()->SetPlaybackRange(0, 30);
		if (bWithPlayerBinding)
		{
			Sequence->GetMovieScene()->AddPossessable(PlayerBindingName.ToString(), ACharacter::StaticClass());
		}
		ALevelSequenceActor* Actor = nullptr;
		ULevelSequencePlayer::CreateLevelSequencePlayer(World, Sequence, FMovieSceneSequencePlaybackSettings(), Actor);
		if (Actor)
		{
			Actor->Tags.Add(IntroTag);
		}
		return Actor;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaDungeonIntroStartGameplayTest,
	"Metropia.Dungeon.Intro.StartGameplayIsIdempotent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaDungeonIntroStartGameplayTest::RunTest(const FString& Parameters)
{
	// 테스트 월드의 GameState는 던전용이 아니라서 BattleBoardManager 확인이 오류 로그를 남긴다.
	AddExpectedError(TEXT("EnsureBattleBoardMapManager"), EAutomationExpectedErrorFlags::Contains, 0);

	MetropiaDungeonIntroTests::FSession Session;
	TestFalse(TEXT("Not started before StartGameplay"), Session.Mode->IsGameplayStarted());
	TestFalse(TEXT("Board timer waits for gameplay"), Session.IsBoardTimerActive());

	Session.Mode->StartGameplay();
	TestTrue(TEXT("Started"), Session.Mode->IsGameplayStarted());
	TestTrue(TEXT("Board timer starts with gameplay"), Session.IsBoardTimerActive());

	const FTimerHandle FirstHandle = Session.Mode->BoardTimerHandle;
	Session.Mode->StartGameplay();
	TestTrue(TEXT("Second call keeps the same timer"), Session.Mode->BoardTimerHandle == FirstHandle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaDungeonIntroFallbackTest,
	"Metropia.Dungeon.Intro.StartsImmediatelyWithoutUsableSequence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaDungeonIntroFallbackTest::RunTest(const FString& Parameters)
{
	AddExpectedError(TEXT("EnsureBattleBoardMapManager"), EAutomationExpectedErrorFlags::Contains, 0);

	{
		MetropiaDungeonIntroTests::FSession Session;
		Session.CallBeginIntro();
		TestTrue(TEXT("No tagged sequence starts immediately"), Session.Mode->IsGameplayStarted());
		TestFalse(TEXT("No intro is playing"), Session.Mode->IsIntroPlaying());
	}
	{
		MetropiaDungeonIntroTests::FSession Session;
		ALevelSequenceActor* Actor = Session.MakeIntroSequence(false);
		Session.CallBeginIntro();
		TestTrue(TEXT("Sequence without Player binding is skipped"), Session.Mode->IsGameplayStarted());
		TestFalse(TEXT("Sequence without Player binding does not play"), Actor->GetSequencePlayer()->IsPlaying());
	}
	{
		MetropiaDungeonIntroTests::FSession Session;
		ALevelSequenceActor* Actor = Session.MakeIntroSequence(true);
		Session.CallBeginIntro();
		TestTrue(TEXT("Missing player controller skips the intro"), Session.Mode->IsGameplayStarted());
		TestFalse(TEXT("Missing player controller does not play"), Actor->GetSequencePlayer()->IsPlaying());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaDungeonIntroFinishTest,
	"Metropia.Dungeon.Intro.StartsGameplayWhenSequenceStops",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaDungeonIntroFinishTest::RunTest(const FString& Parameters)
{
	AddExpectedError(TEXT("EnsureBattleBoardMapManager"), EAutomationExpectedErrorFlags::Contains, 0);

	MetropiaDungeonIntroTests::FSession Session;
	ALevelSequenceActor* Actor = Session.MakeIntroSequence(true);
	ULevelSequencePlayer* Player = Actor->GetSequencePlayer();

	// BeginIntro가 하는 바인딩을 흉내 낸다. 플레이어가 없는 테스트 월드라서 직접 이어 붙인다.
	FScriptDelegate Handler;
	Handler.BindUFunction(Session.Mode, TEXT("HandleIntroSequenceFinished"));
	Player->OnStop.Add(Handler);
	Session.Mode->bIntroPlaying = true;
	Session.Mode->ActiveIntroSequencePlayer = Player;
	Player->Play();

	TestTrue(TEXT("Intro is playing"), Session.Mode->IsIntroPlaying());
	TestFalse(TEXT("Gameplay waits for the sequence"), Session.Mode->IsGameplayStarted());
	TestFalse(TEXT("Board timer waits for the sequence"), Session.IsBoardTimerActive());

	Player->Stop();
	TestTrue(TEXT("Stopping the sequence starts gameplay"), Session.Mode->IsGameplayStarted());
	TestFalse(TEXT("Intro is no longer playing"), Session.Mode->IsIntroPlaying());
	TestTrue(TEXT("Board timer starts after the sequence"), Session.IsBoardTimerActive());
	TestFalse(TEXT("Stop handler is unbound"), Player->OnStop.IsBound());

	// 이미 시작한 뒤에 연출 종료 신호가 다시 와도 무시한다.
	const FTimerHandle Handle = Session.Mode->BoardTimerHandle;
	Session.CallIntroFinished();
	TestTrue(TEXT("Late finish signal is ignored"), Session.Mode->BoardTimerHandle == Handle);
	return true;
}

#endif
