#include "MetropiaBattleBoardMapManagerActor.h"

#include "MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardRuleComponent.h"
#include "Metropia/Components/BattleBoard/MetropiaBoardGraphComponent.h"
#include "Metropia/Components/BattleBoard/MetropiaBoardSpawnComponent.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyMapMoverComponent.h"
#include "Metropia/Enemy/MetropiaRivalPlayerEnemy.h"
#include "Net/UnrealNetwork.h"

AMetropiaBattleBoardMapManagerActor::AMetropiaBattleBoardMapManagerActor()
{
	PrimaryActorTick.bCanEverTick = false;	
	
	bReplicates = true;	
	bAlwaysRelevant = true; // 거리와 상관없이 리플리케이션
	
	GraphComponent = CreateDefaultSubobject<UMetropiaBoardGraphComponent>(TEXT("GraphComponent"));
	SpawnComponent = CreateDefaultSubobject<UMetropiaBoardSpawnComponent>(TEXT("SpawnComponent"));
	RuleComponent = CreateDefaultSubobject<UMetropiaBoardRuleComponent>(TEXT("RuleComponent"));
}

/**
 * @note TAG : Rival 적 스폰 시작 지점
 */
void AMetropiaBattleBoardMapManagerActor::BeginPlay()
{
	Super::BeginPlay();

	EnsureInitialized();
	SpawnPVPEnemies();
}

void AMetropiaBattleBoardMapManagerActor::GetLifetimeReplicatedProps(
	TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AMetropiaBattleBoardMapManagerActor, pvpEnemies);
}

/**
 * @brief 플랫폼 수집 함수
 * @authors 이성호
 */
void AMetropiaBattleBoardMapManagerActor::EnsureInitialized()
{
	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::EnsureInitialized GraphComponent is nullptr"));
		return;
	}
	
	GraphComponent->EnsureInitialized();
}

const TMap<EStationLineType, FStationPlatformArray>& AMetropiaBattleBoardMapManagerActor::GetPlatformMap()
{
	EnsureInitialized();

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::GetPlatformMap GraphComponent is nullptr"));
		static const TMap<EStationLineType, FStationPlatformArray> EmptyPlatformMap;
		return EmptyPlatformMap;
	}

	return GraphComponent->GetPlatformMap();
}

/**
 * @brief 수집한 플랫폼 엑터 중 랜덤한 위치 값을 반환하는 함수
 */
FVector AMetropiaBattleBoardMapManagerActor::GetRandomSpawnLocation(
	bool bIsRivalSpawn,
	EStationLineType& outType,
	AMetropiaBattleBoardPlatformActor*& outPlatform)
{
	EnsureInitialized();
	outPlatform = nullptr;

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::GetRandomSpawnLocation GraphComponent is nullptr"));
		return GetActorLocation();
	}

	if (!SpawnComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::GetRandomSpawnLocation SpawnComponent is nullptr"));
		return GetActorLocation();
	}

	return SpawnComponent->GetRandomSpawnLocation(GraphComponent, bIsRivalSpawn, outType, outPlatform);
}

/**
 * @brief 시작점 데이터와 도착점 데이터를 통해 도착점으로 이동할 수 있는지 확인하는 함수
 */
bool AMetropiaBattleBoardMapManagerActor::CheckCanReachToDestination(
	const FSubwayLocationData& startData, 
	const FSubwayLocationData& destinationData, 
	int moveCount)
{
	EnsureInitialized();

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::CheckCanReachToDestination GraphComponent is nullptr"));
		return false;
	}
	
	return GraphComponent->CheckCanReachToDestination(startData, destinationData, moveCount);
}

/**
 * @brief pvp 피스 엑터 위치를 CurrentLocationData로 적용 시키는 함수
 */
void AMetropiaBattleBoardMapManagerActor::ApplyEnemyPieceActorToCurrentLocation()
{
	UE_LOG(LogTemp, Display, TEXT("AMetropiaBattleBoardMapManagerActor::ApplyEnemyPieceActorToCurrentLocation : ApplyEnemyPieceActorToCurrentLocation callded"));
	
	for (TObjectPtr<AMetropiaRivalPlayerEnemy> enemy : pvpEnemies)
	{
		if (!enemy) continue;
		
		UMetropiaEnemyMapMoverComponent* moverComponet = enemy->mapMoverComponent;
		if (moverComponet)
		{
			moverComponet->InitPieceActor();
		}
	}
}

/**
 * @brief 플랫폼 엑터의 상태를 설정하는 함수
 */
void AMetropiaBattleBoardMapManagerActor::SetPlatformState(
	EStationLineType lineType,
	FName areaName,
	EPlatformStateType flag,
	bool bEnabled)
{
	EnsureInitialized();

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::SetPlatformState GraphComponent is nullptr"));
		return;
	}

	if (!RuleComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::SetPlatformState RuleComponent is nullptr"));
		return;
	}
	
	RuleComponent->SetPlatformState(GraphComponent, lineType, areaName, flag, bEnabled);

#if WITH_EDITOR
	Modify();
#endif
}

/**
 * @brief 탈출 가능성이 있는 노드 중 num값 만큼 활성화하는 함수
 */
void AMetropiaBattleBoardMapManagerActor::ActiveEscapeNodes(int num)
{
	EnsureInitialized();

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::ActiveEscapeNodes GraphComponent is nullptr"));
		return;
	}

	if (!RuleComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::ActiveEscapeNodes RuleComponent is nullptr"));
		return;
	}

	RuleComponent->ActiveEscapeNodes(GraphComponent, num);
}

/**
 * @brief BFS 탐색으로 range 범위의 노드를 찾는 함수
 */
TArray<AMetropiaBattleBoardPlatformActor*> AMetropiaBattleBoardMapManagerActor::GetPlatformsInRange(
	const FSubwayLocationData& currentLocationData,
	int32 range)
{
	EnsureInitialized();

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::GetPlatformsInRange GraphComponent is nullptr"));
		return {};
	}
	
	return GraphComponent->GetPlatformsInRange(currentLocationData, range);
}

bool AMetropiaBattleBoardMapManagerActor::FindPathBFS(
	const FSubwayLocationData& startLocationData,
	const FSubwayLocationData& endLocationData,
	TArray<FSubwayLocationData>& outPath)
{
	EnsureInitialized();

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::FindPathBFS GraphComponent is nullptr"));
		outPath.Empty();
		return false;
	}

	return GraphComponent->FindPathBFS(startLocationData, endLocationData, outPath);
}

void AMetropiaBattleBoardMapManagerActor::SpawnPVPEnemies()
{
	// note
	// 해당 클래스 엑터는 HasAutority를 통해 권위가 있는 경우에만 실행하도록 되어있다.
	// 클라이언트에서 따로 생성된 엑터 (non-replicated local actor)라면 HasAutority가 true가 될 수 있지만
	// 260602 기준 문제가 없으므로 수정없이 둔다.
	// 만약 복제 문제가 생길경우 다음과 같이 변경한다.
	// 1. 스폰 여부 변수를 복제하고 확인하여 적을 생성한다.
	// 2. GetNetMode() == NM_Client면 무시하도록 방어 코드를 추가한다.
	
	if (!HasAuthority())
	{
		return;
	}
	
	if (GetNetMode() == NM_Client)
	{
		return;
	}
	
	if (!pvpEnemyClass)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::SpawnPVPEnemies pvpEnemyClass is nullptr"));
		return;
	}
	
	if (NumEnemies <= 0)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::SpawnPVPEnemies NumEnemies <= 0"));
		return;
	}
	
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::SpawnPVPEnemies World is nullptr"));
		return;
	}
	
	pvpEnemies.Empty();
	
	for (int32 i = 0; i < NumEnemies; ++i)
	{
		EStationLineType OutType = EStationLineType::Green;
		AMetropiaBattleBoardPlatformActor* OutPlatform = nullptr;
		FVector SpawnLocation = GetRandomSpawnLocation(true, OutType, OutPlatform);
		
		if (!OutPlatform)
		{
			UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::SpawnPVPEnemies SpawnLocation is nullptr"));			
			continue;
		}
		
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		
		AMetropiaRivalPlayerEnemy* SpawnedEnemy = World->SpawnActor<AMetropiaRivalPlayerEnemy>(
			pvpEnemyClass,
			SpawnLocation,
			FRotator::ZeroRotator,
			SpawnParams);

		if (!IsValid(SpawnedEnemy))
		{
			UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapManagerActor::SpawnPVPEnemies SpawnActor failed"));
			continue;
		}
		
		pvpEnemies.Add(SpawnedEnemy);
		if (UMetropiaEnemyMapMoverComponent* mapMoverComp = SpawnedEnemy->mapMoverComponent)
		{			
			mapMoverComp->SetCurrentLocationData({OutType, OutPlatform});
			mapMoverComp->InitPieceActor();
			// mapMoverComp->CreateRandomMoveTimer(); 
			OutPlatform->AddOccupant(SpawnedEnemy);
		}
	}
}

void AMetropiaBattleBoardMapManagerActor::OnRep_PVPEnemies()
{
	ApplyEnemyPieceActorToCurrentLocation();
}
