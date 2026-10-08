#include "MetropiaBTTask_EnemySetState.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"

UMetropiaBTTask_EnemySetState::UMetropiaBTTask_EnemySetState()
{
	NodeName = TEXT("Set State");
}

EBTNodeResult::Type UMetropiaBTTask_EnemySetState::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);
	
	AMetropiaEnemyCharacterBase* enemy = Cast<AMetropiaEnemyCharacterBase>(OwnerComp.GetAIOwner()->GetPawn());

	if (!enemy)
	{
		return EBTNodeResult::Failed;
	}

	//Blackboard
	OwnerComp.GetBlackboardComponent()->SetValueAsEnum(GetSelectedBlackboardKey(),
		(uint8)CurrentState);
	
	//Pawn
	enemy->SetState(CurrentState);

	return EBTNodeResult::Succeeded;
}
