/*
* [261019] 전투 결과창 표시용 처치 수(KillCount) 복제 및 SetKillCount 추가
*/
// @date 2026-10-19
#include "MetropiaDungeonGameState.h"

#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Net/UnrealNetwork.h"

void AMetropiaDungeonGameState::BeginPlay()
{
	Super::BeginPlay();
	
	// 보드 시간 초기화
	// LeftBoardTime = MaxBoardTime;
	// SetCurrentRound(1); // 라운드 시간 초기화
}

void AMetropiaDungeonGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AMetropiaDungeonGameState, LeftBoardTime);
	DOREPLIFETIME(AMetropiaDungeonGameState, CurrentRound);
	DOREPLIFETIME(AMetropiaDungeonGameState, KillCount);
	DOREPLIFETIME(AMetropiaDungeonGameState, BattleBoardMapManager);
	DOREPLIFETIME(AMetropiaDungeonGameState, LeftGamePlayTime);
}

void AMetropiaDungeonGameState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
}

void AMetropiaDungeonGameState::OnRep_BattleBoardMapManager()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!IsValid(PC))
	{
		return;
	}

	AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(PC->GetPawn());
	if (!IsValid(Character))
	{
		return;
	}

	Character->TryCreateBattleBoardMap();
	BattleBoardMapManager->ApplyEnemyPieceActorToCurrentLocation();
}

void AMetropiaDungeonGameState::OnRep_LeftBoardTime()
{
	OnChangeBoardTimeDelegate.Broadcast(LeftBoardTime);
}

void AMetropiaDungeonGameState::OnRep_CurrentRound()
{
	OnChangeBoardRoundDelegate.Broadcast(CurrentRound);
}

void AMetropiaDungeonGameState::OnRep_PlayerPieceActors()
{
	UE_LOG(LogTemp, Display, TEXT("AMetropiaGameState::OnRep_PlayerPieceActors : PlayerPieceActor Notify"));
}

void AMetropiaDungeonGameState::OnRep_LeftGamePlayTime()
{
	// ... 
}

void AMetropiaDungeonGameState::SetLeftBoardTime(int32 value)
{
	LeftBoardTime = value;
	
	if (HasAuthority())
	{
		OnChangeBoardTimeDelegate.Broadcast(value);
	}	
}

int32 AMetropiaDungeonGameState::GetLeftBoardTime() const
{
	return LeftBoardTime;
}

void AMetropiaDungeonGameState::SetCurrentRound(int32 value)
{
	CurrentRound = value;
	
	if (HasAuthority())
	{
		OnChangeBoardRoundDelegate.Broadcast(value);
		OnPostChangeBoardRoundDelegate.Broadcast(value);
	}	
}

int32 AMetropiaDungeonGameState::GetCurrentRound()
{
	return CurrentRound;
}

void AMetropiaDungeonGameState::SetKillCount(int32 value)
{
	if (!HasAuthority()) // 복제값이므로 서버만 쓴다.
	{
		return;
	}

	KillCount = value;
}

int32 AMetropiaDungeonGameState::GetMaxRound()
{
	return MaxRound;
}

int32 AMetropiaDungeonGameState::GetMaxLeftBoardTime()
{
	return MaxBoardTime;
}

int32 AMetropiaDungeonGameState::GetMaxGamePlayTime()
{
	return static_cast<int32>(MaxGamePlayTime);
}

AMetropiaBattleBoardMapManagerActor* AMetropiaDungeonGameState::GetBattleBoardMapManager() const
{
	return BattleBoardMapManager;
}

void AMetropiaDungeonGameState::SetBattleBoardMapManager(AMetropiaBattleBoardMapManagerActor* InBattleBoardMapManager)
{
	if (!HasAuthority()) // GameState는 Server와 Client모두 접근할 수 있으므로 추가
	{
		return;
	}

	BattleBoardMapManager = InBattleBoardMapManager;
}

void AMetropiaDungeonGameState::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);

	OnPlayerStateAddedDelegate.Broadcast(PlayerState); // 플레이어 생성 요청
}

void AMetropiaDungeonGameState::RemovePlayerState(APlayerState* PlayerState)
{
	Super::RemovePlayerState(PlayerState);

	OnPlayerStateRemovedDelegate.Broadcast(PlayerState); // 플레이어 제거 요청
	// note : 아직 게임 종료에 대한 내용이 작성되어 있지 않음. 해당 주석은 제거 내용이 반영되었으면 제거할 것
}
