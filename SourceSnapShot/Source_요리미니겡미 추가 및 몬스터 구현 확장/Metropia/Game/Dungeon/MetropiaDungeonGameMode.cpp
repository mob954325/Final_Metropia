/**
 * @class : 블루프린트로 만들어 관리하기 위한 게임모드 클래스
 * @authors : 이창진
 */


#include "MetropiaDungeonGameMode.h"

#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "NakamaSubsystem.h"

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

	SetBoardTimer(); // note -> 시간이 증가하는 타이머 생성
}

void AMetropiaDungeonGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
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

	EStationLineType outType;
	AMetropiaBattleBoardPlatformActor* outPlatform = nullptr;

	// 플레이어를 배치한다.
	FVector SpawnLocation = MapManager->GetRandomSpawnLocation(false, outType, outPlatform);
	if (!outPlatform)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaGameMode::PostLogin : OutPlatform is nullptr"));
		return;
	}

	UE_LOG(LogTemp, Error, TEXT("AMetropiaGameMode::PostLogin : Set spawn point %s"), *outPlatform->GetActorNameOrLabel());
	playerState->SetCurrentLocationData({outType, outPlatform });

	APawn* Pawn = NewPlayer->GetPawn();
	if (!IsValid(Pawn))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaGameMode::PostLogin : Pawn is nullptr"));
		return;
	}

	// SetActorLocation은 스윕/인크로치먼트 보정 없이 위치만 덮어써서, 바닥 메시와 겹치거나
	// CharacterMovementComponent가 이전 위치의 상태(속도/바닥 판정)를 그대로 들고 있게 만들 수 있다.
	// TeleportTo는 FindTeleportSpot으로 겹침을 보정하고, ACharacter에서는 CMC의
	// bJustTeleported를 세팅해 새 위치에서 바닥을 다시 판정하게 한다.
	if (!Pawn->TeleportTo(SpawnLocation, Pawn->GetActorRotation()))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaGameMode::PostLogin : TeleportTo failed, location may be blocked. Location=%s Pawn=%s"),
			*SpawnLocation.ToString(), *GetNameSafe(Pawn));
	}

	outPlatform->AddOccupant(Pawn);
}

void AMetropiaDungeonGameMode::Logout(AController* Exiting)
{
	FinishMatch();
	Super::Logout(Exiting);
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

/**
 * @brief Nakama에 종료 결과를 보낸다.
 * @author 이성호
 * @note TAG : 매치 종료 시 결과 내용 전송 시점
 * @details 해당 함수를 호출하면 nakama storage에 결과 데이터를 보낸다.
 */
void AMetropiaDungeonGameMode::FinishMatch()
{
	FPvpMatchResult Result;
	Result.MatchId = TEXT("local_test_match_001");

	// Nakama 매칭으로 들어온 경우에는 Subsystem의 CurrentNakamaMatchId를 사용
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNakamaSubsystem* Nakama = GI->GetSubsystem<UNakamaSubsystem>())
		{
			const FString NakamaMatchId = Nakama->GetCurrentNakamaMatchId();
			if (!NakamaMatchId.IsEmpty())
			{
				Result.MatchId = NakamaMatchId;
			}
		}
	}

	AMetropiaDungeonGameState* GS = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (!GS)
	{
		return;
	}

	FString WinnerUserId;

	for (APlayerState* BasePS : GameState->PlayerArray)
	{
		AMetropiaDungeonPlayerState* PS = Cast<AMetropiaDungeonPlayerState>(BasePS);
		if (!PS)
		{
			continue;
		}

		FString playerUID = PS->GetNakamaUserId();
		if (PS->GetNakamaUserId() == "")
		{
			UE_LOG(LogTemp, Warning, TEXT("[Nakama] NakamaUserId is empty."));
			continue;
		}

		// 정보 저장
		FPvpPlayerResult PlayerResult;
		PlayerResult.UserId = playerUID;
		PlayerResult.Kills = PS->Kills;
		PlayerResult.Score = PS->Score;

		// 플레이어 추가
		Result.Players.Add(PlayerResult);
		Result.MatchDurationSec = GS->GetLeftBoardTime();

		if (PS->bIsWinner)
		{
			WinnerUserId = playerUID;
		}
	}

	Result.WinnerUserId = WinnerUserId;

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNakamaSubsystem* Nakama = GI->GetSubsystem<UNakamaSubsystem>())
		{
			Nakama->SubmitMatchResult(Result); // 해당 함수가 Nakama docker 서버의 save_match_result RPC로 Json을 보냄.
		}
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
