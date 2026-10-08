#include "MetropiaRivalEnemyAIController.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyMapMoverComponent.h"
#include "Metropia/Enemy/MetropiaRivalPlayerEnemy.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Net/UnrealNetwork.h"

class AMetropiaRivalPlayerEnemy;

void AMetropiaRivalEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	AMetropiaDungeonGameState* gs = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (gs)
	{
		cachedMapManagerComponent = gs->GetBattleBoardMapManager();
	}
	
	AMetropiaRivalPlayerEnemy* EnemyCharacter = Cast<AMetropiaRivalPlayerEnemy>(InPawn);
	if (EnemyCharacter)
	{
		cachedMoverComponent  = EnemyCharacter->FindComponentByClass<UMetropiaEnemyMapMoverComponent>();
	}


	SyncNodeMoveStateToBlackboard();
}

void AMetropiaRivalEnemyAIController::SetNodeMoveState(ENodeMoveState newState)
{
	if (nodeMoveState == newState)
	{
		return;
	}

	if (cachedMoverComponent)
	{
		cachedMoverComponent->ClearTimer(); // 상태가 변경되면 기존 타이머를 제거한다.		
	}
	
	nodeMoveState = newState;
	SyncNodeMoveStateToBlackboard();
}

void AMetropiaRivalEnemyAIController::SetNoiseMoveTarget(const FSubwayLocationData& inData)
{
	AMetropiaRivalPlayerEnemy* EnemyCharacter =
	Cast<AMetropiaRivalPlayerEnemy>(GetPawn());

	if (!EnemyCharacter)
	{
		return;
	}

	if (!cachedMoverComponent)
	{
		return;
	}

	FSubwayLocationData CurrentNode = cachedMoverComponent->GetCurrentLocationData();
	FSubwayLocationData NoiseNode = inData;

	TArray<FSubwayLocationData> PathNodes;

	const bool bFoundPath = cachedMapManagerComponent->FindPathBFS(
		CurrentNode,
		NoiseNode,
		PathNodes
	);

	if (!bFoundPath)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to find path to noise node."));
		return;
	}
	
	for (FSubwayLocationData data : PathNodes)
	{
		UE_LOG(LogTemp, Warning, TEXT("PathNode : %s"), *data.nodeActor->GetNodeData().AreaName);		
	}

	cachedMoverComponent->SetPathNodes(PathNodes);
}

void AMetropiaRivalEnemyAIController::GetLifetimeReplicatedProps(
	TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AMetropiaRivalEnemyAIController, nodeMoveState);
}

void AMetropiaRivalEnemyAIController::SyncNodeMoveStateToBlackboard()
{
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();
	if (!BlackboardComp)
	{
		return;
	}

	BlackboardComp->SetValueAsEnum(
		nodeMoveStateKeyName,
		static_cast<uint8>(nodeMoveState)
	);
}

void AMetropiaRivalEnemyAIController::OnRep_NodeMoveState()
{
}
