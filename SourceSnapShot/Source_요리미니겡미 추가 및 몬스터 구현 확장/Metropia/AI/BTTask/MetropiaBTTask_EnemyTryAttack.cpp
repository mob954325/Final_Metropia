#include "MetropiaBTTask_EnemyTryAttack.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"

UMetropiaBTTask_EnemyTryAttack::UMetropiaBTTask_EnemyTryAttack()
{
	NodeName = TEXT("Enemy Try Attack");
}

/**
 * @brief Blackboard에서 공격 대상을 확인하고 캐싱한다.
 */
bool UMetropiaBTTask_EnemyTryAttack::CanActivate()
{
	UBehaviorTreeComponent* ownerComp = cachedOwnerComp.Get();
	if (!ownerComp)
	{
		return false;
	}

	UBlackboardComponent* blackboardComp = ownerComp->GetBlackboardComponent();
	if (!blackboardComp)
	{
		return false;
	}

	UObject* targetObject = blackboardComp->GetValueAsObject(targetActorKey.SelectedKeyName);
	AActor* targetActor = Cast<AActor>(targetObject);
	if (!targetActor)
	{
		return false;
	}

	// 실제 사거리/쿨다운 검사는 TryAttack 내부의 CanTryAttack이 담당하므로
	// 여기서는 타겟만 캐싱한다.
	cachedTargetActor = targetActor;

	return true;
}

/**
 * @brief 확정된 핸들로 TryAttack을 호출한다. (사거리/쿨다운/lastAttackTime은 TryAttack이 처리)
 * @return 공격 가능 여부
 */
bool UMetropiaBTTask_EnemyTryAttack::ActivateAbility()
{
	AMetropiaEnemyCharacterBase* enemy = Cast<AMetropiaEnemyCharacterBase>(cachedPawn.Get());
	AActor* targetActor = cachedTargetActor.Get();
	if (!enemy || !targetActor)
	{
		return false;
	}

	return enemy->TryAttack(targetActor, activeAbilityHandle);
}
/**
 * @brief base 상태 초기화에 더해 타겟 캐시를 초기화한다. 
 */
void UMetropiaBTTask_EnemyTryAttack::ResetTaskState()
{
	Super::ResetTaskState();

	cachedTargetActor.Reset();
}
