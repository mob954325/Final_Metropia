#include "MetropiaDungeonPlayerState.h"

#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlayerPieceActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/ACtor/BattleBoard/MetropiaBattleBoardMapNodeActor.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardInputComponent.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Net/UnrealNetwork.h"

void AMetropiaDungeonPlayerState::BeginPlay()
{
	Super::BeginPlay();	
		
	AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GetWorld()->GetGameState());
	if (GS != nullptr)
	{
		GS->OnChangeBoardRoundDelegate.AddDynamic(this, &AMetropiaDungeonPlayerState::ResetMovecountDelegateWrapper);
	}
	
	ResetMoveCount();
}

void AMetropiaDungeonPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMetropiaDungeonPlayerState, CurrentSubWayLocationData);
	DOREPLIFETIME(AMetropiaDungeonPlayerState, TargetSubWayLocationData);
}

/**
 * @brief 플레이어 피스 엑터 등록함수
 */
void AMetropiaDungeonPlayerState::SetPlayerPiece(AMetropiaBattleBoardPlayerPieceActor* playerPiece)
{
	if (!IsValid(playerPiece))
	{
		return;
	}

	const FString PawnName = IsValid(GetPawn()) ? GetPawn()->GetName() : TEXT("NoPawn");

	UE_LOG(LogTemp, Display, TEXT("AMetropiaPlayerState::SetPlayerPiece %s -> %s"), 
		*PawnName,
		*playerPiece->GetName());

	PlayerPieceActor = playerPiece;
}

TObjectPtr<AMetropiaBattleBoardPlayerPieceActor> AMetropiaDungeonPlayerState::GetPlayerPieceActor()
{
	return PlayerPieceActor;
}

FSubwayLocationData AMetropiaDungeonPlayerState::GetCurrentLocationData() const
{
	return CurrentSubWayLocationData;
}

void AMetropiaDungeonPlayerState::SetCurrentLocationData(FSubwayLocationData data)
{
	if (!HasAuthority())
	{
		return;
	}
	
	CurrentSubWayLocationData = data;
	
	ApplyCurrentSubwayLocation();
	
	// ForceNetUpdate();
}

FSubwayLocationData AMetropiaDungeonPlayerState::GetTargetLocationData() const
{
	return TargetSubWayLocationData;
}

void AMetropiaDungeonPlayerState::SetTargetLocationData(FSubwayLocationData data)
{
	if (!HasAuthority())
	{
		return;
	}
	
	TargetSubWayLocationData = data;
}

void AMetropiaDungeonPlayerState::DecreaseMoveCount(int value)
{
	if (value < 0)
	{
		UE_LOG(LogTemp, Warning , TEXT("AMetropiaPlayerState::SetCurrentIndex DecreaseMoveCount value is negative"));
		return;
	}
	
	if (RemainMoveCount <= 0)
	{
		UE_LOG(LogTemp, Warning , TEXT("AMetropiaPlayerState::SetCurrentIndex RemainMoveCount is 0"));		
		return;
	}
	
	RemainMoveCount -= value;
}

int AMetropiaDungeonPlayerState::GetRemainMoveCount() const
{
	return RemainMoveCount;
}

void AMetropiaDungeonPlayerState::ResetMoveCount()
{
	RemainMoveCount = MaxMoveCount;
}

/** 
 * @brief 라운드 변경 시 호출될 함수
 * @details 움직임 카운트 초기화, 이동할 수 있는 위치인지 확인
 */
void AMetropiaDungeonPlayerState::ResetMovecountDelegateWrapper(int32 currentRound)
{
	ResetMoveCount();
	CheckMove();
}

/**
 * @brief 플레이어 위치 갱신하는 함수
 * @details CurrentSubWayLocationData와 TargetSubWayLocationData의 nodeActor를 비교해서 다르면 이동한다.
 *			이동 후 CurrentLocationData를 TargetSubWyLocationData로 변경한다.
 */
void AMetropiaDungeonPlayerState::CheckMove()
{
	// 서버 실행 보장?
	if (!HasAuthority())
	{
		return;
	}

	if (!CurrentSubWayLocationData.nodeActor || !TargetSubWayLocationData.nodeActor)
	{
		return;
	}

	if (CurrentSubWayLocationData.nodeActor == TargetSubWayLocationData.nodeActor)
	{
		return;
	}
	
	if (AMetropiaBattleBoardPlatformActor* PlatformActor = TargetSubWayLocationData.nodeActor)
	{
		FSubwayLocationData NewData = CurrentSubWayLocationData;
		NewData.lineType = PlatformActor->StationLineType;
		NewData.nodeActor = TargetSubWayLocationData.nodeActor;
		SetCurrentLocationData(NewData);
		
		// 플레이어 위치 갱신
		FVector newLocation = TargetSubWayLocationData.nodeActor->GetActorLocation();
		newLocation.Z = newLocation.Z + 200.f;		
		GetPawn()->SetActorLocation(newLocation); // 플레이어 위치 옮기기		
		
		AMetropiaPlayerController* pc = Cast<AMetropiaPlayerController>(GetPawn()->GetController());
		if (!pc)
		{
			UE_LOG(LogTemp, Error, TEXT("AMetropiaDungeonPlayerState::CheckMove : AMetropiaCharacter is nullptr"));
			return;
		}
		
		UMetropiaBattleBoardInputComponent* inputComp = pc->GetComponentByClass<UMetropiaBattleBoardInputComponent>();
		if (inputComp)
		{
			inputComp->CloseMap(pc->GetCharacter()); // 이동 후 맵 닫기
		}
	}
}

/*
 * @brief 피스 엑터 적용 함수 
 */
void AMetropiaDungeonPlayerState::ApplyCurrentSubwayLocation()
{
	UE_LOG(LogTemp, Error, TEXT("call apply currentSubwayLocation"));
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	
	if (!PlayerPieceActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaPlayerState::ApplyCurrentSubwayLocation ApplyCurrentSubwayLocation playerPieceActor is nullptr"));
		return;
	}

	if (!CurrentSubWayLocationData.nodeActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaPlayerState::ApplyCurrentSubwayLocation ApplyCurrentSubwayLocation nodeActor is nullptr"));
		return;
	}

	AMetropiaBattleBoardMapNodeActor* MiniMapNodeActor =
		CurrentSubWayLocationData.nodeActor->GetMiniMapNodeActor();

	if (!MiniMapNodeActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaPlayerState::ApplyCurrentSubwayLocation ApplyCurrentSubwayLocation MiniMapNodeActor is nullptr"));
		return;
	} 
	
	PlayerPieceActor->SetLocationByData(this);
}

void AMetropiaDungeonPlayerState::OnRep_CurrentSubWayLocationData()
{
	ApplyCurrentSubwayLocation();
}

void AMetropiaDungeonPlayerState::OnRep_TargetSubWayLocationData()
{
}

void AMetropiaDungeonPlayerState::OnRep_RemainMoveCount()
{
}
