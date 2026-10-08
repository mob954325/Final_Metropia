#include "MetropiaEnemyMapMoverComponent.h"

#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaEnemyPieceActor.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Net/UnrealNetwork.h"

UMetropiaEnemyMapMoverComponent::UMetropiaEnemyMapMoverComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMetropiaEnemyMapMoverComponent::BeginPlay()
{
	Super::BeginPlay();
	AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GetWorld()->GetGameState());
	if (GS != nullptr)
	{
		// note : 글로벌 타임 제거로 사용 안함 ( 260602 : 이성호 )
		// GS->OnChangeBoardRoundDelegate.AddDynamic(this, &UMetropiaEnemyMapMoverComponent::ResetMovecountDelegateWrapper);
	}
	
	ResetMoveCount();
}

void UMetropiaEnemyMapMoverComponent::GetLifetimeReplicatedProps(
	TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMetropiaEnemyMapMoverComponent, CurrentSubWayLocationData);
	DOREPLIFETIME(UMetropiaEnemyMapMoverComponent, TargetSubWayLocationData);	
	DOREPLIFETIME(UMetropiaEnemyMapMoverComponent, RemainMoveCount);
	DOREPLIFETIME(UMetropiaEnemyMapMoverComponent, minNodeMoveTime);
	DOREPLIFETIME(UMetropiaEnemyMapMoverComponent, maxNodeMoveTime);
}

void UMetropiaEnemyMapMoverComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	ClearPieceActor();
	ClearTimer();
	
	Super::OnComponentDestroyed(bDestroyingHierarchy);	
}

void UMetropiaEnemyMapMoverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearPieceActor();
	ClearTimer();	
	
	Super::EndPlay(EndPlayReason);
}

void UMetropiaEnemyMapMoverComponent::SpawnPieceActor()
{
	if (!EnemyPieceActorClass)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaEnemyMapMoverComponent::SpawnPieceActor : EnemyPieceActorClass null"));		
		return;
	}
	
	if (PieceActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaEnemyMapMoverComponent::SpawnPieceActor : EnemyPieceActor is already spawned"));
		return;		
	}
	
	AMetropiaEnemyPieceActor* SpawnedPiece = GetWorld()->SpawnActor<AMetropiaEnemyPieceActor>(
		EnemyPieceActorClass,
		FVector::Zero(),
		FRotator::ZeroRotator);

	if (!IsValid(SpawnedPiece))
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaEnemyMapMoverComponent::SpawnPieceActor : PieceActor spawn failed"));
		return;
	}
	
	PieceActor = SpawnedPiece;
}

TObjectPtr<AMetropiaEnemyPieceActor> UMetropiaEnemyMapMoverComponent::GetPieceActor()
{
	return PieceActor;
}

FSubwayLocationData UMetropiaEnemyMapMoverComponent::GetCurrentLocationData() const
{
	return CurrentSubWayLocationData;
}

void UMetropiaEnemyMapMoverComponent::SetCurrentLocationData(FSubwayLocationData data)
{
	if (!CheckAutority())
	{
		return;
	}
	
	CurrentSubWayLocationData = data;
	
	ApplyCurrentSubwayLocation();
}

FSubwayLocationData UMetropiaEnemyMapMoverComponent::GetTargetLocationData() const
{
	return TargetSubWayLocationData;
}

void UMetropiaEnemyMapMoverComponent::SetTargetLocationData(FSubwayLocationData data)
{
	if (!CheckAutority())
	{
		return;
	}
	
	TargetSubWayLocationData = data;
}

void UMetropiaEnemyMapMoverComponent::DecreaseMoveCount(int value)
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

int UMetropiaEnemyMapMoverComponent::GetRemainMoveCount() const
{
	return RemainMoveCount;
}

void UMetropiaEnemyMapMoverComponent::InitPieceActor()
{
	SpawnPieceActor();
	ApplyCurrentSubwayLocation();
}

void UMetropiaEnemyMapMoverComponent::SetPathNodes(const TArray<FSubwayLocationData>& inPathNodes)
{
	pathNodes.Empty();

	for (const FSubwayLocationData& node : inPathNodes)
	{
		if (node.nodeActor)
		{
			pathNodes.Add(node);
		}
	}

	currentPathIndex = 0;
}

bool UMetropiaEnemyMapMoverComponent::SetTargetLocationByPath()
{
	// note
	// 완전히 해당 위치로 갔을 때만 false를 반환한다.
	
	FTimerManager& timerManager = GetWorld()->GetTimerManager();
	if (currentPathIndex >= pathNodes.Num() && !timerManager.TimerExists(randomTimerHandle))
	{
		return false; // 배열 내용 다 소화함.
	}
	
	if (!timerManager.TimerExists(randomTimerHandle)) // 타이머가 없을 때만 실행한다.
	{
		float randomTime = FMath::FRandRange(minNodeMoveTime, maxNodeMoveTime);
		CreateTargetMoveTimer(pathNodes[currentPathIndex++], randomTime);
		return true;		
	}
	
	return true;		
}

bool UMetropiaEnemyMapMoverComponent::TryCreateRandomMoveTimer()
{	
	FTimerManager& timerManager = GetWorld()->GetTimerManager();
	if (!timerManager.TimerExists(randomTimerHandle)) // 타이머가 없을 때만 실행한다.
	{
		CreateRandomMoveTimer();
		return true;		
	}
	else
	{
		return false;		
	}
}

void UMetropiaEnemyMapMoverComponent::SetMinNodeMoveTime(float newMinNodeMoveTime)
{
	if (!CheckAutority())
	{
		return;
	}
	
	minNodeMoveTime = newMinNodeMoveTime;
}

void UMetropiaEnemyMapMoverComponent::SetMaxNodeMoveTime(float newMaxNodeMoveTime)
{
	if (!CheckAutority())
	{
		return;
	}
	
	maxNodeMoveTime = newMaxNodeMoveTime;
}

void UMetropiaEnemyMapMoverComponent::ResetMoveCount()
{
	RemainMoveCount = MaxMoveCount;
}

void UMetropiaEnemyMapMoverComponent::MoveToRandomNodeLocation()
{
	RandomMove();
	ResetMoveCount();
	CheckMove();
}

void UMetropiaEnemyMapMoverComponent::MoveToTargetNodeLocation(FSubwayLocationData targetData)
{	
	if (!TargetMove(targetData))
	{ 
		return; 
	}
	
	RandomMove();
	ResetMoveCount();
	CheckMove();
}

void UMetropiaEnemyMapMoverComponent::ResetMovecountDelegateWrapper(int32 currentRound)
{
	MoveToRandomNodeLocation();
}

void UMetropiaEnemyMapMoverComponent::CheckMove()
{
	AActor* owner = GetOwner();
	if (!owner)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaEnemyMapMoverComponent::CheckMove : owner is nullptr"));
		return;
	}
	
	if (!owner->HasAuthority())
	{
		return;
	}

	AMetropiaBattleBoardPlatformActor* currentNode = CurrentSubWayLocationData.nodeActor;
	AMetropiaBattleBoardPlatformActor* targetNode = TargetSubWayLocationData.nodeActor;
	
	if (!currentNode || !targetNode)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaEnemyMapMoverComponent::CheckMove : invaild nodeActor data"));
		return;
	}

	if (currentNode == targetNode)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaEnemyMapMoverComponent::CheckMove : targetNode Data is same as current node data"));
		return;
	}
	
	if (!IsValid(owner))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaEnemyMapMoverComponent::CheckMove : invalid pawn"));
		return;
	}
	
	currentNode->RemoveOccupant(owner);
	targetNode->AddOccupant(owner);
	
	if (AMetropiaBattleBoardPlatformActor* PlatformActor = TargetSubWayLocationData.nodeActor)
	{
		FSubwayLocationData NewData = CurrentSubWayLocationData;
		NewData.lineType = PlatformActor->StationLineType;
		NewData.nodeActor = TargetSubWayLocationData.nodeActor;
		SetCurrentLocationData(NewData);
		
		// 위치 갱신
		FVector newLocation = TargetSubWayLocationData.nodeActor->GetSpawnLocation();
		owner->SetActorLocation(newLocation); // 위치 옮기기		
	}
}

bool UMetropiaEnemyMapMoverComponent::IsPatrolRange(const AMetropiaBattleBoardPlatformActor* platform)
{
	if (!platform)
	{
		return false;
	}
	
	// 적에게 태그가 없으면 무조건 허용
	if (AllowedPatrolTags.IsEmpty())
	{
		return true;
	}
	
	return platform->PatrolTags.HasAny(AllowedPatrolTags); 
}

void UMetropiaEnemyMapMoverComponent::ClearPieceActor()
{
	if (PieceActor)
	{
		GetWorld()->DestroyActor(PieceActor);
		PieceActor = nullptr;
	}
}

void UMetropiaEnemyMapMoverComponent::ClearTimer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(randomTimerHandle);
	}
}

void UMetropiaEnemyMapMoverComponent::ApplyCurrentSubwayLocation()
{
	if (PieceActor)
	{
		PieceActor->SetLocationByData(CurrentSubWayLocationData);
	}		
	else
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaEnemyMapMoverComponent::ApplyCurrentSubwayLocation %s has no piece actor"), *GetOwner()->GetName());
	}
}

void UMetropiaEnemyMapMoverComponent::OnRep_CurrentSubWayLocationData()
{
	ApplyCurrentSubwayLocation();
}

void UMetropiaEnemyMapMoverComponent::OnRep_TargetSubWayLocationData()
{
}

void UMetropiaEnemyMapMoverComponent::OnRep_RemainMoveCount()
{
}

void UMetropiaEnemyMapMoverComponent::OnRep_MinNodeMoveTime()
{
}

void UMetropiaEnemyMapMoverComponent::OnRep_MaxNodeMoveTime()
{
}

/**
 * @brief 적이 어떻게 이동할지 평가하는 함수
 * @authors 이성호
 * @details 
 */
void UMetropiaEnemyMapMoverComponent::RandomMove()
{
	// MapManger를 찾아서 노드 중 랜덤한 위치로 이동
	AMetropiaDungeonGameState* gs = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (!gs)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaEnemyMapMoverComponent::RandomMove : GameState is not MetropiaDungeonGameState"));
		return;
	}
	
	AMetropiaBattleBoardMapManagerActor* mapManager = gs->GetBattleBoardMapManager();
	
	if (!mapManager)
	{
		return;		
	}
	
	if (!CurrentSubWayLocationData.nodeActor)
	{
		return;
	}
	
	TArray<TObjectPtr<AMetropiaBattleBoardPlatformActor>> validPlatforms;
	for (const TObjectPtr<AMetropiaBattleBoardPlatformActor> platform : CurrentSubWayLocationData.nodeActor->ConnectedPlatformActors)
	{
		if (!IsValid(platform))
		{
			continue;
		}
		
		if (!IsPatrolRange(platform))
		{
			continue;
		}
		
		validPlatforms.Add(platform);
	}

	if (validPlatforms.IsEmpty())
	{
		return;
	}
	
	const int32 randomIndex = FMath::RandRange(0, validPlatforms.Num() - 1);
	AMetropiaBattleBoardPlatformActor* randomPlatform = validPlatforms[randomIndex];
	
	FSubwayLocationData selectedLocationData = { randomPlatform->StationLineType, randomPlatform };		
	
	if (mapManager && mapManager->CheckCanReachToDestination(CurrentSubWayLocationData, selectedLocationData, RemainMoveCount))
	{
		SetTargetLocationData({ randomPlatform->StationLineType, randomPlatform });		
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaEnemyMapMoverComponent::RandomMove cant move to Destination"));	
	}	
}

bool UMetropiaEnemyMapMoverComponent::TargetMove(const FSubwayLocationData& targetData)
{
	if (!IsPatrolRange(targetData.nodeActor))
	{
		return false;
	}
	
	AMetropiaDungeonGameState* gs = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (!gs)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaEnemyMapMoverComponent::RandomMove : GameState is not MetropiaDungeonGameState"));
		return false;
	}
	
	AMetropiaBattleBoardMapManagerActor* mapManager = gs->GetBattleBoardMapManager();	
	
	if (mapManager && mapManager->CheckCanReachToDestination(CurrentSubWayLocationData, targetData, RemainMoveCount))
	{		
		SetTargetLocationData({ targetData.lineType, targetData.nodeActor });
		return true;
	}
	
	return false;
}

bool UMetropiaEnemyMapMoverComponent::CheckAutority() const
{
	AActor* owner = GetOwner();
	if (!owner)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaEnemyMapMoverComponent::UMetropiaEnemyMapMoverComponent : owner is nullptr"));
		return false;	
	}
	
	return owner->HasAuthority();
}

/**
 * @brief minNodeMoveTime, maxNodeMoveTime 사이 값을 딜레이로 하는 타이머 생성함수
 * @authors 이성호
 */
void UMetropiaEnemyMapMoverComponent::CreateRandomMoveTimer_Implementation()
{
	AActor* owner = GetOwner();
	if (!owner)
	{
		return;
	}

	FTimerManager& timerManager = owner->GetWorldTimerManager();

	// 이미 타이머가 존재하면 무시
	if (timerManager.TimerExists(randomTimerHandle))
	{
		timerManager.ClearTimer(randomTimerHandle);
	}
	
	float randomTime = FMath::FRandRange(minNodeMoveTime, maxNodeMoveTime);
	
	timerManager.SetTimer(
		randomTimerHandle,
		this,
		&UMetropiaEnemyMapMoverComponent::MoveToRandomNodeLocation,
		randomTime,
		false);
}

void UMetropiaEnemyMapMoverComponent::CreateTargetMoveTimer_Implementation(FSubwayLocationData targetData, float timerTime)
{
	AActor* owner = GetOwner();
	if (!owner)
	{
		return;
	}

	FTimerManager& timerManager = owner->GetWorldTimerManager();

	// 이미 타이머가 존재하면 무시
	if (timerManager.TimerExists(randomTimerHandle))
	{
		timerManager.ClearTimer(randomTimerHandle);
	}
	
	UE_LOG(LogTemp, Warning, TEXT("UMetropiaEnemyMapMoverComponent::CreateTargetMoveTimer : Create Timer, Time : %f"), timerTime);
	timerManager.SetTimer(
		randomTimerHandle,
		[this, targetData]()
		{
			if (!TargetMove(targetData))
			{
				return;
			}
			
			ResetMoveCount();
			CheckMove();
		},
		timerTime,
		false);
}
