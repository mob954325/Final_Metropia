#include "MetropiaBTTask_TryRandomMoveNode.h"

#include "AIController.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyMapMoverComponent.h"

class UMetropiaEnemyMapMoverComponent;

UMetropiaBTTask_TryRandomMoveNode::UMetropiaBTTask_TryRandomMoveNode()
{
	NodeName = TEXT("Try Random Move Node");
}

EBTNodeResult::Type UMetropiaBTTask_TryRandomMoveNode::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (AIController == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	APawn* ControlledPawn = AIController->GetPawn();
	if (ControlledPawn == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	UMetropiaEnemyMapMoverComponent* MapMoverComponent =
		ControlledPawn->FindComponentByClass<UMetropiaEnemyMapMoverComponent>();

	if (MapMoverComponent == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	const bool bSuccess = MapMoverComponent->TryCreateRandomMoveTimer();

	return bSuccess
		? EBTNodeResult::Succeeded
		: EBTNodeResult::Failed;
}
