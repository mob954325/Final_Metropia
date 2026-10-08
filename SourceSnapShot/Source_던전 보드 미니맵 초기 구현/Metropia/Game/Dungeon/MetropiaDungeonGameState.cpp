#include "MetropiaDungeonGameState.h"
#include "Net/UnrealNetwork.h"

void AMetropiaDungeonGameState::BeginPlay()
{
	Super::BeginPlay();
	
	// 보드 시간 초기화
	LeftBoardTime = MaxBoardTime;
	CurrentRound = 1; // 라운드 시간 초기화
}

void AMetropiaDungeonGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AMetropiaDungeonGameState, LeftBoardTime);
	DOREPLIFETIME(AMetropiaDungeonGameState, CurrentRound);
}

void AMetropiaDungeonGameState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
}

void AMetropiaDungeonGameState::OnRep_LeftBoardTime()
{
	// ...
}

void AMetropiaDungeonGameState::OnRep_CurrentRound()
{
	OnChangeBoardRoundDelegate.Broadcast(CurrentRound);
}

void AMetropiaDungeonGameState::OnRep_PlayerPieceActors()
{
	UE_LOG(LogTemp, Display, TEXT("AMetropiaGameState::OnRep_PlayerPieceActors : PlayerPieceActor Notify"));
}

void AMetropiaDungeonGameState::SetLeftBoardTime(int32 value)
{
	LeftBoardTime = value;
}

int32 AMetropiaDungeonGameState::GetLeftBoardTime()
{
	return LeftBoardTime;
}

void AMetropiaDungeonGameState::SetCurrentRound(int32 value)
{
	if (HasAuthority())
	{
		OnChangeBoardRoundDelegate.Broadcast(value);
	}
	
	CurrentRound = value;
}

int32 AMetropiaDungeonGameState::GetCurrentRound()
{
	return CurrentRound;
}

int32 AMetropiaDungeonGameState::GetMaxRound()
{
	return MaxRound;
}

int32 AMetropiaDungeonGameState::GetMaxLeftBoardTime()
{
	return MaxBoardTime;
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
