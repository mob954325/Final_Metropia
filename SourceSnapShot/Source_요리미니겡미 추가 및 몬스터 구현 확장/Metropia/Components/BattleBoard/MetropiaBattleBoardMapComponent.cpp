#include "MetropiaBattleBoardMapComponent.h"

// #include "MetropiaGameState.h"
#include "Metropia/actor/BattleBoard/MetropiaBattleBoardMapNodeActor.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "Metropia/actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/actor/BattleBoard/MetropiaBattleBoardMapActor.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/Player/MetropiaPlayerController.h"

class AMetropiaDungeonGameState;

UMetropiaBattleBoardMapComponent::UMetropiaBattleBoardMapComponent()
{
	// PrimaryActorTick.bCanEverTick = false;
	
	// bReplicates = true;
	// SetReplicateMovement(true);	
}

/**
 * @brief 지하철 미니맵 엑터를 스폰하는 함수
 * @note TAG : BattleBoardMapActor 스폰 지점
 */
void UMetropiaBattleBoardMapComponent::SpawnMiniMapActor()
{
	if (!BattleBoardMapActorClass)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::CreateBoard : SubwayMapActorClass is empty. Controller=%s"), *GetName());
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::CreateBoard : World is nullptr. Controller=%s"), *GetName());
		return;
	}
	
	// todo 부착할 클래스한테 SetOwner로 등록해야함, 해당 내용이 추가되었으면 주석 제거 할 것.
	AActor* ownerActor = this->GetOwner();
	if (!ownerActor)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::CreateBoard : OnwerActor is nullptr"));
		return;
	}
	
	AController* pc = ownerActor->GetInstigatorController();
	if (!IsValid(pc) || !pc->IsPlayerController())
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::CreateBoard : PlayerController is nullptr"));
		return;
	}
	
	APawn* playerPawn = pc->GetPawn();
	if (!IsValid(playerPawn))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::CreateBoard : playerPawn is nullptr"));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = ownerActor;
	SpawnParams.Instigator = playerPawn;

	// todo 위치 정하기
	FTransform SpawnTransform = FTransform::Identity;
	SpawnTransform.SetLocation({SpawnTransform.GetTranslation().X, 
										SpawnTransform.GetTranslation().Y,
										SpawnTransform.GetLocation().Z + MiniMapSpawnHeight});

	BattleBoardMapActorInstance = World->SpawnActor<AMetropiaBattleBoardMapActor>(
		BattleBoardMapActorClass,
		SpawnTransform,
		SpawnParams
	);

	if (!BattleBoardMapActorInstance)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::CreateBoard : SpawnActor failed. Controller=%s"), *GetName());
		return;
	}
	
	BattleBoardMapActorInstance->GenerateMiniMap();
}

/** 
 * @brief 지하철 미니맵 엑터에 사용할 플레이어 피스 엑터 생성하는 함수
 * @details 해당 함수 실행 전 SubwayMiniActorInstance가 존재해야하며 bAddedAnyPiece = false인지 확인 후 생성
 *			확인 후 해당 캐릭터 클래스의 PlayerState 클래스를 가지고 지하철 미니맵 엑터한테 생성 요청 시도를 한다.
 */
bool UMetropiaBattleBoardMapComponent::TryAddPlayerPieceToMiniMap()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	if (!BattleBoardMapActorInstance)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return false;
	}

	bool bAddedAnyPiece = false;

	// 미니맵 생성 후 모든 PlayerState를 순회해서 로컬 피스를 준비한다.
	for (APlayerState* ps : GS->PlayerArray)
	{
		AMetropiaDungeonPlayerState* MainBoardPS = Cast<AMetropiaDungeonPlayerState>(ps);
		if (!MainBoardPS)
		{
			continue;
		}

		const bool bPieceReady = BattleBoardMapActorInstance->TryAddPlayerPiece(MainBoardPS);
		bAddedAnyPiece = bAddedAnyPiece || bPieceReady;
	}

	return bAddedAnyPiece;
}

/** 
 * @brief 간단한 미니맵 생성 확인함수
 * @details 미니맵 스폰, GameState에 사용할 델리게이트 등록, 플레이어 피스 엑터 스폰 처리.
 */
void UMetropiaBattleBoardMapComponent::EnsureLocalMiniMapReady(APawn* playerPawn)
{	
	if (!IsValid(playerPawn))
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::EnsureLocalMiniMapReady : playerPawn is nullptr"));		
		return; 
	}	
	
	if (GetNetMode() == NM_DedicatedServer)
	{
		UE_LOG(LogTemp, Display, TEXT("UMetropiaBattleBoardMapComponent::EnsureLocalMiniMapReady : NetMode is DedicatedServer, so this function is ignored"));
		return;
	}

	if (!playerPawn->IsLocallyControlled())
	{
		UE_LOG(LogTemp, Display, TEXT("UMetropiaBattleBoardMapComponent::EnsureLocalMiniMapReady : this pawn is not controlled by local"));
		return;
	}

	if (!BattleBoardMapActorInstance)
	{
		SpawnMiniMapActor();

		if (BattleBoardMapActorInstance)
		{
			// BattleBoardMapActorInstance->HiddenMap(true); // mapCapture를 위해 비활성화 주석
		}
	}

	BindGameStateDelegates();
	BindPlayerStateLocationDelegates();

	TryAddPlayerPieceToMiniMap();
}

/**
 * @brief 맵 카메라로 전환하는 함수
 * @authors 이성호
 * @param pc 사용하는 클라이언트의 플레이어 컨트롤러
 * @details 맵 카메라로 뷰를 전환하는 함수
 *			해당 클라이언트의 PlayerController로 실행되어야하기 때문에 Client RPC 함수로 처리한다.
 */
void UMetropiaBattleBoardMapComponent::ToggleViewTargetToMapCamera_Implementation(APlayerController* pc)
{
	if (!pc)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::SetViewTargetToMapCamera player controller is nullptr"));
		return;
	}
	
	if (!BattleBoardMapActorInstance)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::SetViewTargetToMapCamera BattleBoardMapActorInstance is nullptr"));
		return;
	}
	
	if (BattleBoardMapActorInstance->IsHidden())
	{
		APawn* playerPawn = pc->GetPawn();
		if (!playerPawn)
		{
			UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::SetViewTargetToMapCamera playerPawn is nullptr"));
			return;
		}
		
		pc->SetViewTarget(playerPawn);
	}
	else
	{
		pc->SetViewTarget(BattleBoardMapActorInstance); // 언리얼의 카메라 시스템은 매개변수의 액터에 붙어있는 카메라 컴포넌트로 잡는다.		
	}
}

/**
 * @brief GameState의 PlayerStateAdded, RemovedPlayerState 이벤트 등록 함수
 */
void UMetropiaBattleBoardMapComponent::BindGameStateDelegates()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AMetropiaDungeonGameState* GS = World->GetGameState<AMetropiaDungeonGameState>();
	if (!GS)
	{
		return;
	}

	GS->OnPlayerStateAddedDelegate.AddUniqueDynamic(
		this,
		&UMetropiaBattleBoardMapComponent::HandlePlayerStateAdded
	);

	GS->OnPlayerStateRemovedDelegate.AddUniqueDynamic(
		this,
		&UMetropiaBattleBoardMapComponent::HandlePlayerStateRemoved
	);
}

void UMetropiaBattleBoardMapComponent::BindPlayerStateLocationDelegates()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return;
	}

	for (APlayerState* PlayerState : GS->PlayerArray)
	{
		BindPlayerStateLocationDelegate(Cast<AMetropiaDungeonPlayerState>(PlayerState));
	}
}

void UMetropiaBattleBoardMapComponent::BindPlayerStateLocationDelegate(AMetropiaDungeonPlayerState* PlayerState)
{
	if (!IsValid(PlayerState))
	{
		return;
	}

	PlayerState->OnCurrentSubwayLocationChangedDelegate.AddUniqueDynamic(
		this,
		&UMetropiaBattleBoardMapComponent::HandlePlayerCurrentLocationChanged
	);
}

void UMetropiaBattleBoardMapComponent::HandlePlayerStateAdded(APlayerState* addedPlayerState)
{
	if (!IsValid(addedPlayerState))
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::HandlePlayerStateAdded : playerState is nullptr"));
		return;
	}
	
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!IsValid(OwnerPawn))
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::HandlePlayerStateAdded : owner pawn is nullptr"));
		return;
	}
	
	if (!OwnerPawn->IsLocallyControlled())
	{
		UE_LOG(LogTemp, Display, TEXT("UMetropiaBattleBoardMapComponent::HandlePlayerStateAdded : owner pawn is not controlled by local"));
		return;
	}

	AMetropiaDungeonPlayerState* DungeonPlayerState = Cast<AMetropiaDungeonPlayerState>(addedPlayerState);
	BindPlayerStateLocationDelegate(DungeonPlayerState);
	TryAddPlayerPieceToMiniMap();
}

void UMetropiaBattleBoardMapComponent::HandlePlayerStateRemoved(APlayerState* removedPlayerState)
{
	AMetropiaDungeonPlayerState* DungeonPlayerState = Cast<AMetropiaDungeonPlayerState>(removedPlayerState);
	if (!IsValid(DungeonPlayerState))
	{
		return;
	}
	
	DungeonPlayerState->OnCurrentSubwayLocationChangedDelegate.RemoveDynamic(
		this,
		&UMetropiaBattleBoardMapComponent::HandlePlayerCurrentLocationChanged
	);
}

void UMetropiaBattleBoardMapComponent::HandlePlayerCurrentLocationChanged(AMetropiaDungeonPlayerState* PlayerState)
{
	if (!IsValid(PlayerState) || !BattleBoardMapActorInstance)
	{
		return;
	}

	if (!BattleBoardMapActorInstance->MovePlayerPieceToCurrentLocation(PlayerState))
	{
		BattleBoardMapActorInstance->TryAddPlayerPiece(PlayerState);
	}
}

/**
 * @brief SetMiniMapHidden를 현재 IsHidden값을 이용해 엑터 숨기는 함수
 */
void UMetropiaBattleBoardMapComponent::SetMiniMapHiddenToggle()
{
	if (!BattleBoardMapActorInstance)
	{
		return;
	}
	
	SetMiniMapHidden(!BattleBoardMapActorInstance->IsHidden());
}

void UMetropiaBattleBoardMapComponent::SetMiniMapHidden(bool hidden)
{
	AActor* ownerActor = GetOwner();
	if (!IsValid(ownerActor))
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::SetMiniMapHidden : owner is nullptr"));
		return;
	}
	
	if (!BattleBoardMapActorInstance)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::SetMiniMapHidden : MapActorInstacne is nullptr"));
		return;
	}
	
	BattleBoardMapActorInstance->HiddenMap(hidden);
	BattleBoardMapActorInstance->SetActorHiddenInGame(BattleBoardMapActorInstance->IsHidden());
	
	// 맵을 볼 때만 갱신한다.
	//if (!BattleBoardMapActorInstance->IsHidden())
	//{
	//	// FVector NewPosition = GetOwner()->GetActorLocation(); // 현재 맵 엑터 위치		
	//	// BattleBoardMapActorInstance->SetActorRelativeLocation(NewPosition);
	//}		
	
	APawn* ownerPawn = Cast<APawn>(ownerActor);
	if (!ownerPawn)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::SetMiniMapHidden : Owner is not APawn"));
		return;
	}

	APlayerController* pc = Cast<APlayerController>(ownerPawn->GetController());
	if (!pc)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::SetMiniMapHidden : PlayerController is nullptr"));
		return;
	}
	
	ToggleViewTargetToMapCamera(pc);
	
}

/** 
 * @brief 서버한테 캐릭터가 움직일거라고 요청하는 함수
 * @details playerState의 TargetLocationData를 수정하여 OnRep함수를 호출한다.
 */
void UMetropiaBattleBoardMapComponent::RequestServerToMoveMap_Implementation(AMetropiaDungeonPlayerState* data, AMetropiaBattleBoardMapNodeActor* nodeActor)
{
	if (!IsValid(data))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerCharacter::RequestServerToMoveMap_Implementation : no playerState found"));
		return;
	}
	
	if (!IsValid(nodeActor))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerCharacter::RequestServerToMoveMap_Implementation : nodeActor is nullptr"));
		return;
	}
	
	// server -> 요청 -> 서버에서 변경 + 리플리케이션 ( clinet 모두 변경 ) 
	AMetropiaBattleBoardPlatformActor* platformActor = nodeActor->GetPlatformActor();
	FSubwayLocationData currLocationData = data->GetCurrentLocationData();
	FSubwayLocationData selectedLocationData = { platformActor->StationLineType, platformActor };	
	
	AMetropiaDungeonGameState* gs = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (!gs)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardMapComponent::RequestServerToMoveMap : GameState is not MetropiaDungeonGameState"));
		return;
	}
	
	AMetropiaBattleBoardMapManagerActor* mapManager = gs->GetBattleBoardMapManager();
	if (mapManager && mapManager->CheckCanReachToDestination(currLocationData, selectedLocationData, data->GetRemainMoveCount()))
	{
		data->SetTargetLocationData({ platformActor->StationLineType, platformActor });				
		data->CreateMoveTimer();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBattleBoardMapComponent::RequestServerToMoveMap_Implementation cant move to Destination"));
	}	
}
