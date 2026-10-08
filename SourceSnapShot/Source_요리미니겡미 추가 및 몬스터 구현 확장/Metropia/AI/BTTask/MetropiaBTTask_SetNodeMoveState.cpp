#include "MetropiaBTTask_SetNodeMoveState.h"

#include "AIController.h"
#include "Metropia/AI/MetropiaRivalEnemyAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Metropia/Enemy/MetropiaRivalPlayerEnemy.h"

UMetropiaBTTask_SetNodeMoveState::UMetropiaBTTask_SetNodeMoveState()
{
}

EBTNodeResult::Type UMetropiaBTTask_SetNodeMoveState::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);
	
	AMetropiaRivalPlayerEnemy* enemy = Cast<AMetropiaRivalPlayerEnemy>(OwnerComp.GetAIOwner()->GetPawn());
	if (!enemy)
	{
		return EBTNodeResult::Failed;
	}	
	
	AMetropiaRivalEnemyAIController* controller = enemy->GetController<AMetropiaRivalEnemyAIController>();	
	if (!controller)
	{
		return EBTNodeResult::Failed;
	}
	
	controller->SetNodeMoveState(CurrentState);

	return EBTNodeResult::Succeeded;
}
