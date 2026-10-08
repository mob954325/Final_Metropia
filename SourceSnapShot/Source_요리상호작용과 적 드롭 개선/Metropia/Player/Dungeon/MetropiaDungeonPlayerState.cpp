#include "MetropiaDungeonPlayerState.h"

#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardInputComponent.h"
#include "Metropia/Components/Character/MetropiaNoiseComponent.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Net/UnrealNetwork.h"

void AMetropiaDungeonPlayerState::BeginPlay()
{
	Super::BeginPlay();	
		
	AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GetWorld()->GetGameState());
	if (GS != nullptr)
	{
		// note : 글로벌 타이머 제거 하면서 이벤트 등록도 같이 제거 ( 260602 : 이성호 )
		// GS->OnChangeBoardRoundDelegate.AddDynamic(this, &AMetropiaDungeonPlayerState::ResetMovecountDelegateWrapper);
	}
	
	ResetMoveCount();
}

void AMetropiaDungeonPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMetropiaDungeonPlayerState, CurrentSubWayLocationData);
	DOREPLIFETIME(AMetropiaDungeonPlayerState, TargetSubWayLocationData);
	DOREPLIFETIME(AMetropiaDungeonPlayerState, NakamaUserId);
	DOREPLIFETIME(AMetropiaDungeonPlayerState, RemainMoveCount);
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
	OnCurrentSubwayLocationChangedDelegate.Broadcast(this);
	
	// 좌측 상단에 이름 갱신
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_SetText_TextBlock_Map(
		GetOwner(), 
		FText::FromString(data.nodeActor->GetNodeData().AreaName));		
	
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

/**
 * @brief 노드 맵 이동 시 타이머를 생성하는 함수
 * @authors 이성호
 */
void AMetropiaDungeonPlayerState::CreateMoveTimer_Implementation()
{
	// note
	// PlayerState의 Location 데이터와 캐릭터는 리플리케이션되어있으므로
	// 타이머는 서버에서만 실행해도 된다고 생각함.
	
	if (!HasAuthority())
	{
		return;
	}
	
	GetWorldTimerManager().ClearTimer(moveTimerHandle);
	GetWorldTimerManager().SetTimer(
		moveTimerHandle,
		this,
		&AMetropiaDungeonPlayerState::MoveToTargetNodeLocation,
		moveTimerDelay,
		false);
}

void AMetropiaDungeonPlayerState::ResetMoveCount()
{
	RemainMoveCount = MaxMoveCount;
}

void AMetropiaDungeonPlayerState::MoveToTargetNodeLocation()
{
	ResetMoveCount();
	CheckMove();   
}

/** 
 * @brief 라운드 변경 시 호출될 함수
 * @details 움직임 카운트 초기화, 이동할 수 있는 위치인지 확인
 */
void AMetropiaDungeonPlayerState::OnRoundChangeDelegateWrapper(int32 currentRound)
{
	MoveToTargetNodeLocation();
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
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaDungeonPlayerState::CheckMove : has no authority"));
		return;
	}

	AMetropiaBattleBoardPlatformActor* currentNode = CurrentSubWayLocationData.nodeActor;
	AMetropiaBattleBoardPlatformActor* targetNode = TargetSubWayLocationData.nodeActor;
	
	if (!currentNode || !targetNode)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaDungeonPlayerState::CheckMove : invaild nodeActor data"));
		return;
	}

	if (currentNode == targetNode)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaDungeonPlayerState::CheckMove : targetNode Data is same as current node data"));
		return;
	}
	
	APawn* ownerPawn = GetPawn();

	if (!IsValid(ownerPawn))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaDungeonPlayerState::CheckMove : invalid pawn"));
		return;
	}
	
	currentNode->RemoveOccupant(ownerPawn);
	targetNode->AddOccupant(ownerPawn);
	
	if (AMetropiaBattleBoardPlatformActor* PlatformActor = TargetSubWayLocationData.nodeActor)
	{
		FSubwayLocationData NewData = CurrentSubWayLocationData;
		NewData.lineType = PlatformActor->StationLineType;
		NewData.nodeActor = TargetSubWayLocationData.nodeActor;
		SetCurrentLocationData(NewData);
		
		// 플레이어 위치 갱신
		// SetActorLocation은 스윕/인크로치먼트 보정 없이 위치만 덮어써서 바닥과 겹치거나
		// CharacterMovementComponent가 이전 위치의 상태(속도/바닥 판정)를 그대로 들고 있게
		// 만들 수 있다(PostLogin의 스폰 배치와 동일한 문제). TeleportTo로 교체한다.
		FVector newLocation = TargetSubWayLocationData.nodeActor->GetSpawnLocation();
		if (!ownerPawn->TeleportTo(newLocation, ownerPawn->GetActorRotation()))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("AMetropiaDungeonPlayerState::CheckMove : TeleportTo failed, location may be blocked. Location=%s Pawn=%s"),
				*newLocation.ToString(), *GetNameSafe(ownerPawn));
		}

		if (AMetropiaPlayerController* OwnerPC = Cast<AMetropiaPlayerController>(ownerPawn->GetController()))
		{
			OwnerPC->ClientPlayNodemapMoveSound();
		}
	}
	
	UMetropiaNoiseComponent* noiseComp = ownerPawn->GetComponentByClass<UMetropiaNoiseComponent>();
	if (noiseComp)
	{
		noiseComp->EmitNoise(ENoiseType::Move, CurrentSubWayLocationData);
	}
}

void AMetropiaDungeonPlayerState::CloseBattleBoard()
{
	AMetropiaPlayerController* pc = Cast<AMetropiaPlayerController>(GetPawn()->GetController());
	if (!pc)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaDungeonPlayerState::CheckMove : AMetropiaCharacter is nullptr"));
		return;
	}
		
	UMetropiaBattleBoardInputComponent* inputComp = pc->GetComponentByClass<UMetropiaBattleBoardInputComponent>();
	if (inputComp)
	{
		inputComp->CloseBattleBoard();
	}
}

float AMetropiaDungeonPlayerState::GetMoveTimerDelay() const
{
	return moveTimerDelay;
}

FString AMetropiaDungeonPlayerState::GetNakamaUserId() const
{
	return NakamaUserId;
}

void AMetropiaDungeonPlayerState::SetNakamaUserId(FString userId)
{
	if (!HasAuthority())
	{
		return;
	}
	
	if (NakamaUserId != "")
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaDungeonPlayerState::SetNakamaUserId : Player already has Nakama UID"));
		return;	
	}
	
	NakamaUserId = userId;
}

void AMetropiaDungeonPlayerState::OnRep_CurrentSubWayLocationData()
{
	OnCurrentSubwayLocationChangedDelegate.Broadcast(this);
}

void AMetropiaDungeonPlayerState::OnRep_TargetSubWayLocationData()
{
}

void AMetropiaDungeonPlayerState::OnRep_RemainMoveCount()
{
}

void AMetropiaDungeonPlayerState::OnRep_NakamaUserId()
{
}
