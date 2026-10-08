#include "MetropiaBTTask_CheckOccupant.h"

#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/AI/MetropiaRivalEnemyAIController.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyMapMoverComponent.h"

UMetropiaBTTask_CheckOccupant::UMetropiaBTTask_CheckOccupant()
{
	NodeName = TEXT("Check Occupant");
}

EBTNodeResult::Type UMetropiaBTTask_CheckOccupant::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AMetropiaRivalEnemyAIController* aiController = Cast<AMetropiaRivalEnemyAIController>(OwnerComp.GetAIOwner());
	if (aiController == nullptr)
	{
		return EBTNodeResult::Failed;
	}
	
	APawn* pawn = aiController->GetPawn();
	if (pawn == nullptr)
	{
		return EBTNodeResult::Failed;
	}
	
	 UMetropiaEnemyMapMoverComponent* moverComp = pawn->GetComponentByClass<UMetropiaEnemyMapMoverComponent>();
	if (!moverComp)
	{
		return EBTNodeResult::Failed;
	}
	
	const FSubwayLocationData locationData = moverComp->GetCurrentLocationData();
	AMetropiaBattleBoardPlatformActor* platform = locationData.nodeActor;
	if (!locationData.nodeActor)
	{
		return EBTNodeResult::Failed;
	}
	
	
	int32 occupantNum = platform->GetOccupants().Num();	
	
	if (targetCondition == EComparisonOperator::GreaterThan)
	{
		// 보다 크다
		if (checkActorNum > occupantNum)
		{
			aiController->SetNodeMoveState(targetState);
		}
		
	}
	else if (targetCondition == EComparisonOperator::LessThan)
	{
		// 보다 작다
		if (checkActorNum < occupantNum)
		{
			aiController->SetNodeMoveState(targetState);			
		}
	}	
	
	return EBTNodeResult::Succeeded;
}
