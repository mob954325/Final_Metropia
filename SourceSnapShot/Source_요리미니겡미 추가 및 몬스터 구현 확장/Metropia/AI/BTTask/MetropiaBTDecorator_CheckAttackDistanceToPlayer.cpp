#include "MetropiaBTDecorator_CheckAttackDistanceToPlayer.h"

#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"

UMetropiaBTDecorator_CheckAttackDistanceToPlayer::UMetropiaBTDecorator_CheckAttackDistanceToPlayer()
{
	NodeName = TEXT("Check Distance To Player");
}

bool UMetropiaBTDecorator_CheckAttackDistanceToPlayer::CalculateRawConditionValue(
	UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory
) const
{
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp)
	{
		return false;
	}

	const AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(
		BlackboardComp->GetValueAsObject(GetSelectedBlackboardKey())
	);

	if (!Player)
	{
		return false;
	}

	const AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		return false;
	}

	const AMetropiaEnemyCharacterBase* EnemyCharacter =
		Cast<AMetropiaEnemyCharacterBase>(AIController->GetPawn());

	if (!EnemyCharacter)
	{
		return false;
	}

	const float Distance = FVector::Dist2D(
		EnemyCharacter->GetActorLocation(),
		Player->GetActorLocation()
	);
	
	UMetropiaEnemyStatsDataAsset* EnemyData = EnemyCharacter->AIData;
	if (!EnemyData)
	{
		return false;
	}
	
	const float TargetDistance = EnemyData->EnemyStats.AttackRange; // 설정된 공격 범위 감지
	
	switch (TargetCondition)
	{
	case EComparisonOperator::GreaterThan:
		return Distance > TargetDistance;

	case EComparisonOperator::LessThan:
		return Distance < TargetDistance;

	case EComparisonOperator::GreaterEqualThan:
		return Distance >= TargetDistance;

	case EComparisonOperator::LessEqualThan:
		return Distance <= TargetDistance;

	default:
		return false;
	}
}
