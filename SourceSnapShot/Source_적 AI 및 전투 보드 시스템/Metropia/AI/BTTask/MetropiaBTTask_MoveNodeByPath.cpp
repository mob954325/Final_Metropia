#include "MetropiaBTTask_MoveNodeByPath.h"

#include "AIController.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/AI/MetropiaRivalEnemyAIController.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyMapMoverComponent.h"

class AMetropiaRivalEnemyAIController;
class UMetropiaEnemyMapMoverComponent;

UMetropiaBTTask_MoveNodeByPath::UMetropiaBTTask_MoveNodeByPath()
{
	NodeName = TEXT("Move To Target By Path");
}

EBTNodeResult::Type UMetropiaBTTask_MoveNodeByPath::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* aiController = OwnerComp.GetAIOwner();
	if (aiController == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	APawn* controlledPawn = aiController->GetPawn();
	if (controlledPawn == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	UMetropiaEnemyMapMoverComponent* mapMoverComponent =
		controlledPawn->FindComponentByClass<UMetropiaEnemyMapMoverComponent>();

	if (mapMoverComponent == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	const bool bSetTargetLocation = mapMoverComponent->SetTargetLocationByPath();

	// 경로 이동이 안끝남 ( True )
	if (bSetTargetLocation)
	{
		// 		
	}
	else
	{
		// 경로 이동이 끝남 ( False )
		AMetropiaRivalEnemyAIController* RivalAIController =
			Cast<AMetropiaRivalEnemyAIController>(aiController);

		if (RivalAIController == nullptr)
		{
			return EBTNodeResult::Failed;
		}

		// 해당 노드에 점유하는 캐릭터가 2명이상이면 Encounter 상태로 변경한다.
		FSubwayLocationData currnetLocationData = mapMoverComponent->GetCurrentLocationData(); 
		if (HasEnoughActorsOnCurrentPlatform(currnetLocationData))
		{
			RivalAIController->SetNodeMoveState(EncounterState);	
		}
		else
		{
			RivalAIController->SetNodeMoveState(NonEncounterState);			
		}		
	}
	
	return EBTNodeResult::Succeeded;
}

bool UMetropiaBTTask_MoveNodeByPath::HasEnoughActorsOnCurrentPlatform(const FSubwayLocationData& currentLocationData)
{
	AMetropiaBattleBoardPlatformActor* platformActor = currentLocationData.nodeActor;
	if (platformActor == nullptr)
	{
		return false;
	}
	
	return platformActor->GetOccupants().Num() > 1;
}
