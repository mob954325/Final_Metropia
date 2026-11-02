/*
* [261102] 태그 시퀀스 시작 연출 후 플레이를 시작하는 StartGameplay 추가, 보드 타이머를 StartGameplay로 이동
* [261102] 연출 종료 시 시퀀서가 바꾼 애님 인스턴스를 원래 ABP로 복구해 Idle로 복귀
* @date 2026-11-02
* [261019] AddKillCount 추가
* @date 2026-10-19
* [261008] Nakama 매치 결과 전송(FinishMatch) 및 Logout 오버라이드 제거
* @date 2026-10-08
* [261006] BeginPlay에서 상호작용 DT 적용 및 종료 시 컴포넌트 정리 연결
* @date 2026-10-06
*/
/**
 * @class : 블루프린트로 만들어 관리하기 위한 게임모드 클래스
 * @authors : 이창진
 */


#include "MetropiaDungeonGameMode.h"

#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "Metropia/Audio/MetropiaSoundSubsystem.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Components/Interaction/MetropiaInteractionDataInitializerComponent.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "MovieScenePossessable.h"
#include "MovieSceneSequence.h"
#include "MovieSceneObjectBindingID.h"
#include "TimerManager.h"

namespace
{
/**
 * @brief 시퀀스에서 지정한 이름의 최상위 Possessable 바인딩을 찾는다.
 * @details Binding Tag는 Python으로 만들 수 없어 이름으로 찾는다. 없으면 유효하지 않은 ID를 돌려준다.
 */
FMovieSceneObjectBindingID FindNamedBindingID(UMovieSceneSequence* Sequence, const FName BindingName)
{
	UMovieScene* MovieScene = IsValid(Sequence) ? Sequence->GetMovieScene() : nullptr;
	if (!MovieScene)
	{
		return FMovieSceneObjectBindingID();
	}

	const FString Name = BindingName.ToString();
	const FMovieScenePossessable* Possessable = MovieScene->FindPossessable(
		[&Name](FMovieScenePossessable& Candidate)
		{
			return !Candidate.GetParent().IsValid() && Candidate.GetName() == Name;
		});
	if (!Possessable)
	{
		return FMovieSceneObjectBindingID();
	}
	return FMovieSceneObjectBindingID(UE::MovieScene::FFixedObjectBindingID(Possessable->GetGuid(), MovieSceneSequenceID::Root));
}
}

AMetropiaDungeonGameMode::AMetropiaDungeonGameMode()
{
	InteractionDataInitializerComponent = CreateDefaultSubobject<UMetropiaInteractionDataInitializerComponent>(
		TEXT("InteractionDataInitializerComponent"));
}

/**
 * @note TAG : BattleBoardManager 생성 + 탈출구 개수만큼 확정.
 */
void AMetropiaDungeonGameMode::InitGameState()
{
	Super::InitGameState();
	EnsureBattleBoardManager();

}

void AMetropiaDungeonGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(InteractionDataInitializerComponent))
	{
		InteractionDataInitializerComponent->InitializeInteractions();
	}

	// 리버브 이펙트 설정
	UMetropiaSoundFunctionLibrary::SetSFXReverbEnabled(this, true);

	// BGM 재생
	UMetropiaSoundFunctionLibrary::PlayBGM(this, TEXT("BGM_Metropia_Combat"));

	// 보드 타이머는 시작 연출이 끝난 뒤 StartGameplay에서 켠다. 플레이어와 컨트롤러가 BeginPlay를 마친 다음 틱에 연출을 시작한다.
	GetWorldTimerManager().SetTimerForNextTick(this, &ThisClass::BeginIntro);
}

void AMetropiaDungeonGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULevelSequencePlayer* Player = ActiveIntroSequencePlayer)
	{
		Player->OnFinished.RemoveDynamic(this, &ThisClass::HandleIntroSequenceFinished);
		Player->OnStop.RemoveDynamic(this, &ThisClass::HandleIntroSequenceFinished);
	}
	ActiveIntroSequencePlayer = nullptr;
	// 월드가 끝나는 중에는 컨트롤러가 함께 사라지므로 입력 컨텍스트를 되돌리지 않고 참조만 비운다.
	IntroCharacter.Reset();
	IntroPlayerController.Reset();

	// 리버브 이펙트 해제
	UMetropiaSoundFunctionLibrary::SetSFXReverbEnabled(this, false);
	
	// BGM 종료
	UMetropiaSoundFunctionLibrary::StopBGM(GetWorld());
	Super::EndPlay(EndPlayReason);
}

/**
 * @brief 시작 연출이 있으면 재생하고, 없거나 재생할 수 없으면 바로 플레이를 시작한다.
 * @details IntroSequenceTag가 붙은 LevelSequenceActor를 연출로 쓴다. 연출은 플레이어 폰을 IntroPlayerBindingTag
 *			바인딩에 연결해 직접 움직인다.
 */
void AMetropiaDungeonGameMode::BeginIntro()
{
	if (bGameplayStarted || bIntroPlaying)
	{
		return;
	}

	if (!TryPlayIntroSequence())
	{
		UE_LOG(LogTemp, Log, TEXT("DungeonIntro : 연출 없이 시작 (태그 '%s' 시퀀스 없음 또는 재생 불가)"), *IntroSequenceTag.ToString());
		StartGameplay();
	}
}

bool AMetropiaDungeonGameMode::TryPlayIntroSequence()
{
	ALevelSequenceActor* SequenceActor = FindIntroSequenceActor();
	if (!IsValid(SequenceActor))
	{
		return false;
	}
	
	ULevelSequencePlayer* Player = SequenceActor->GetSequencePlayer();
	if (!IsValid(Player) || !IsValid(Player->GetSequence()) || Player->IsPlaying() || Player->IsPaused())
	{
		UE_LOG(LogTemp, Warning, TEXT("DungeonGameMode : 시작 연출 시퀀스를 재생할 수 없어 연출 없이 시작합니다. (%s)"), *GetNameSafe(SequenceActor));
		return false;
	}

	// 플레이어 바인딩이 없으면 폰이 움직이지 않으므로 입력을 잠그기 전에 연출 없이 시작한다.
	const FMovieSceneObjectBindingID PlayerBindingID = FindNamedBindingID(Player->GetSequence(), IntroPlayerBindingName);
	if (!PlayerBindingID.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("DungeonGameMode : 시퀀스에 '%s' 바인딩이 없어 연출 없이 시작합니다. (%s)"),
			*IntroPlayerBindingName.ToString(), *GetNameSafe(SequenceActor));
		return false;
	}

	AMetropiaPlayerController* PlayerController = Cast<AMetropiaPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	ACharacter* PlayerCharacter = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!IsValid(PlayerController) || !IsValid(PlayerCharacter))
	{
		UE_LOG(LogTemp, Warning, TEXT("DungeonGameMode : 플레이어 컨트롤러 또는 캐릭터가 없어 연출 없이 시작합니다."));
		return false;
	}

	// 시퀀스가 폰의 위치를 직접 정하므로 이동 컴포넌트가 중력·보정으로 간섭하지 않게 멈춘다.
	if (UCharacterMovementComponent* MovementComponent = PlayerCharacter->GetCharacterMovement())
	{
		MovementComponent->StopMovementImmediately();
		MovementComponent->DisableMovement();
	}
	PlayerController->SetCinematicInputLocked(true);
	IntroPlayerController = PlayerController;
	IntroCharacter = PlayerCharacter;

	SequenceActor->SetBinding(PlayerBindingID, { PlayerCharacter }, false);

	UE_LOG(LogTemp, Log, TEXT("DungeonIntro : 연출 시작 (%s, 폰=%s)"), *GetNameSafe(SequenceActor), *GetNameSafe(PlayerCharacter));
	bIntroPlaying = true;
	ActiveIntroSequencePlayer = Player;
	Player->OnFinished.AddUniqueDynamic(this, &ThisClass::HandleIntroSequenceFinished);
	Player->OnStop.AddUniqueDynamic(this, &ThisClass::HandleIntroSequenceFinished);
	Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Player->GetStartTime().Time, EUpdatePositionMethod::Jump));
	Player->Play();
	return true;
}

ALevelSequenceActor* AMetropiaDungeonGameMode::FindIntroSequenceActor() const
{
	if (IntroSequenceTag.IsNone())
	{
		return nullptr;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClassWithTag(GetWorld(), ALevelSequenceActor::StaticClass(), IntroSequenceTag, FoundActors);
	if (FoundActors.Num() > 1)
	{
		UE_LOG(LogTemp, Warning, TEXT("DungeonGameMode : 태그 %s가 붙은 시퀀스가 여러 개입니다. 첫 번째를 사용합니다."), *IntroSequenceTag.ToString());
	}
	return FoundActors.IsEmpty() ? nullptr : Cast<ALevelSequenceActor>(FoundActors[0]);
}

void AMetropiaDungeonGameMode::HandleIntroSequenceFinished()
{
	if (!bIntroPlaying)
	{
		return;
	}

	if (ULevelSequencePlayer* Player = ActiveIntroSequencePlayer)
	{
		Player->OnFinished.RemoveDynamic(this, &ThisClass::HandleIntroSequenceFinished);
		Player->OnStop.RemoveDynamic(this, &ThisClass::HandleIntroSequenceFinished);
	}
	ActiveIntroSequencePlayer = nullptr;
	StartGameplay();
}

/**
 * @brief 연출 동안 걸어 둔 입력 잠금과 이동 정지를 되돌린다.
 */
void AMetropiaDungeonGameMode::ReleaseIntroLock()
{
	if (ACharacter* PlayerCharacter = IntroCharacter.Get())
	{
		// 시퀀서 Animation 트랙은 메시를 시퀀서용 애님 인스턴스에 묶는다. Keep State로 끝나면 원래 ABP로 돌아오지 않아
		// 마지막 걷기 포즈로 굳으므로, 원래 ABP를 새로 만들어 Idle부터 다시 시작한다.
		if (USkeletalMeshComponent* Mesh = PlayerCharacter->GetMesh())
		{
			const UClass* AnimClass = Mesh->GetAnimClass();
			const UAnimInstance* CurrentAnimInstance = Mesh->GetAnimInstance();
			const bool bNeedsRestore = AnimClass && (!CurrentAnimInstance || CurrentAnimInstance->GetClass() != AnimClass
				|| Mesh->GetAnimationMode() != EAnimationMode::AnimationBlueprint);
			UE_LOG(LogTemp, Log, TEXT("DungeonIntro : ABP 복구 %s (AnimClass=%s, 현재 인스턴스=%s, 모드=%d)"),
				bNeedsRestore ? TEXT("실행") : TEXT("불필요"), *GetNameSafe(AnimClass),
				*GetNameSafe(CurrentAnimInstance ? CurrentAnimInstance->GetClass() : nullptr), static_cast<int32>(Mesh->GetAnimationMode()));
			if (bNeedsRestore)
			{
				Mesh->ClearAnimScriptInstance();
				Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint, true);
				UE_LOG(LogTemp, Log, TEXT("DungeonIntro : ABP 복구 후 인스턴스=%s"), *GetNameSafe(Mesh->GetAnimInstance() ? Mesh->GetAnimInstance()->GetClass() : nullptr));
			}
		}

		if (UCharacterMovementComponent* MovementComponent = PlayerCharacter->GetCharacterMovement())
		{
			if (MovementComponent->MovementMode == MOVE_None)
			{
				MovementComponent->SetDefaultMovementMode();
			}
		}
	}
	if (AMetropiaPlayerController* PlayerController = IntroPlayerController.Get())
	{
		PlayerController->SetCinematicInputLocked(false);
	}
	IntroCharacter.Reset();
	IntroPlayerController.Reset();
}

/**
 * @brief 실제 플레이를 시작한다. 연출 종료·중단 또는 연출이 없을 때 한 번만 실행된다.
 */
void AMetropiaDungeonGameMode::StartGameplay()
{
	if (bGameplayStarted)
	{
		return;
	}
	bGameplayStarted = true;
	bIntroPlaying = false;
	UE_LOG(LogTemp, Log, TEXT("DungeonIntro : StartGameplay 호출"));

	ReleaseIntroLock();
	SetBoardTimer(); // note -> 시간이 증가하는 타이머 생성
	OnGameplayStarted.Broadcast();
}

/**
 * @brief 월드에 배치된 MapManager를 초기화하고 플레이어 생성 후 맵에 랜덤 배치한다.
 * @details AMetropiaSubwayMapManagerActor가 월드에 배치되어 있다는 가정에 진행된다.
 *			해당 클래스에서 수집한 StaionPlatformActor 클래스 중 랜덤 배치를 한다.
 * @note TAG : 플레이어 랜덤 스폰 시작 지점
 */
void AMetropiaDungeonGameMode::PostLogin(APlayerController* NewPlayer)
{
	// note
	// 서버 측면에서는 Super::PostLogin 이후로 PlayerState를 받는게 보장됨.
	// 클라이언트 측면에서는 Super::PostLogin 이후 즉시 PlayerState를 사용하려하면 nullptr일 수 있음.

	Super::PostLogin(NewPlayer);

	AMetropiaDungeonPlayerState* playerState = NewPlayer->GetPlayerState<AMetropiaDungeonPlayerState>();
	if (!IsValid(playerState))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaGameMode::PostLogin : Can't cast to AMetropiaPlayerState"));
		return;
	}

	// todo 로컬에서 호출하기
	AMetropiaBattleBoardMapManagerActor* MapManager = EnsureBattleBoardManager();
	if (!MapManager)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaGameMode::PostLogin : BattleBoardMapManager is nullptr"));
		return;
	}
}

/**
 * @brief BattleBoardMapActor를 생성했는지 확인하고 반환하는 함수
 * @authors 이성호
 * @return 생성되거나 찾은 BattleBoardManagerActor
 * @details BattleBoardMapManager를 찾는데 다음과 같은 과정을 거칩니다.
 *			1. DungeonGameState에서 BattleBoardMapManager가 있는지 확인 후 반환
 *			2. 1번에서 존재하지 않으면 생성하고 반환
 */
AMetropiaBattleBoardMapManagerActor* AMetropiaDungeonGameMode::EnsureBattleBoardManager()
{
	AMetropiaDungeonGameState* dungeonGameState = GetGameState<AMetropiaDungeonGameState>();

	if (!IsValid(dungeonGameState))
	{
		UE_LOG(LogTemp, Error, TEXT("EnsureBattleBoardMapManager : GameState is null"));
		return nullptr;
	}

	AMetropiaBattleBoardMapManagerActor* existingManager =
		dungeonGameState->GetBattleBoardMapManager();

	if (IsValid(existingManager))
	{
		return existingManager;
	}

	// 2. 매니저 스폰
	if (!battleBoardMapManagerClass)
	{
		UE_LOG(LogTemp, Error, TEXT("EnsureBattleBoardMapManager : battleBoardMapManagerClass is null"));
		return nullptr;
	}

	FVector spawnLocation = FVector::ZeroVector;

	AActor* spawnPointActor = GetBattleBoardSpawnPointActor();
	if (IsValid(spawnPointActor))
	{
		spawnLocation = spawnPointActor->GetActorLocation();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMetropiaBattleBoardMapManagerActor* newManager =
		GetWorld()->SpawnActor<AMetropiaBattleBoardMapManagerActor>(
			battleBoardMapManagerClass,
			spawnLocation,
			FRotator::ZeroRotator,
			SpawnParams
		);

	if (!IsValid(newManager))
	{
		UE_LOG(LogTemp, Error, TEXT("EnsureBattleBoardMapManager : Spawn failed"));
		return nullptr;
	}

	newManager->EnsureInitialized();
	dungeonGameState->SetBattleBoardMapManager(newManager);

	newManager->ActiveEscapeNodes(1);

	return newManager;
}

/**
 * @brief 매 1초마다 루프 도는 타이머 만들기
 * @details
 *	1. CreateWeakLambda로 this 체크해서 타이머 추가
 *	2. 매 루프 시 leftTime감소
 *	3. leftTime값이 0이면 라운드 증가
 *		3.1 최대 라운드면 타이머 제거
 */
void AMetropiaDungeonGameMode::SetBoardTimer()
{
	GetWorldTimerManager().SetTimer(
BoardTimerHandle, FTimerDelegate::CreateWeakLambda(this,[this]()
{
		AMetropiaDungeonGameState* GS = GetGameState<AMetropiaDungeonGameState>();
		if (GS != nullptr)
		{
			// 시간 증가
			int32 currnetTime = GS->GetLeftBoardTime();
			currnetTime++;
			GS->SetLeftBoardTime(currnetTime);

			// 시간 감소
			/*int32 leftTime = GS->GetLeftBoardTime();
			leftTime--;
			GS->SetLeftBoardTime(leftTime); // 타이머 감소

			if (leftTime == 0)
			{
				if (GS->GetCurrentRound() >= GS->GetMaxRound()) // 최대 라운드 -> 타이머 제거
				{
					UE_LOG(LogTemp, Warning, TEXT("Game Over !"));
					UKismetSystemLibrary::PrintString(GetWorld(), TEXT("최고 라운드 수에 도달했습니다. 타이머를 제거합니다."));
					GetWorldTimerManager().ClearTimer(BoardTimerHandle);
				}
				else // 라운드 상승
				{
					UE_LOG(LogTemp, Warning, TEXT("Next Round !"));

					GS->SetCurrentRound(GS->GetCurrentRound() + 1);
					GS->SetLeftBoardTime(GS->GetMaxLeftBoardTime());
				}
			}*/
		}
	}),
	1.0f, // 1초마다
	true, // 루프
	0.0f // 첫 딜레이 x
	);
}

void AMetropiaDungeonGameMode::StopBoardTimer()
{
	GetWorldTimerManager().ClearTimer(BoardTimerHandle);
}

void AMetropiaDungeonGameMode::ResetRound()
{
	AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GetWorld()->GetGameState());
	if (GS == nullptr) return;

	// GS->SetCurrentRound(1);
}

void AMetropiaDungeonGameMode::ResetTime()
{
}

void AMetropiaDungeonGameMode::AddKillCount()
{
	AMetropiaDungeonGameState* GS = GetGameState<AMetropiaDungeonGameState>();
	if (IsValid(GS))
	{
		GS->SetKillCount(GS->GetKillCount() + 1);
	}
}

/**
 * @brief BattleMapManagerActor가 스폰할 위치를 찾는 함수
 * @authors 이성호
 * @return battleBoardSpawnPointTag의 태그를 가진 액터 중 첫번째 액터
 * @details battleBoardSpawnPointTag와 일치하는 액터를 찾는다.
 */
AActor* AMetropiaDungeonGameMode::GetBattleBoardSpawnPointActor()
{
	if (IsValid(cachedBattleBoardSpawnPointActor))
	{
		return cachedBattleBoardSpawnPointActor;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsWithTag(
		GetWorld(),
		battleBoardSpawnPointTag,
		FoundActors
	);

	if (FoundActors.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("BattleBoardSpawnPointActor not found by tag: %s"), *battleBoardSpawnPointTag.ToString());
		return nullptr;
	}

	if (FoundActors.Num() > 1)
	{
		UE_LOG(LogTemp, Warning, TEXT("Multiple BattleBoardSpawnPointActors found. First actor will be used."));
	}

	cachedBattleBoardSpawnPointActor = FoundActors[0];
	return cachedBattleBoardSpawnPointActor;
}
