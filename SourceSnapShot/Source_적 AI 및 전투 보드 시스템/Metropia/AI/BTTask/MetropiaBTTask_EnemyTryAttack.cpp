#include "MetropiaBTTask_EnemyTryAttack.h"

#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"

UMetropiaBTTask_EnemyTryAttack::UMetropiaBTTask_EnemyTryAttack()
{
	NodeName = TEXT("Enemy Try Attack");
	
	/*
 	 * cachedOwnerComp, activeAbilityHandle 등의 멤버 변수를
 	 * AI마다 별도로 저장하기 위해 Task 인스턴스를 생성한다.
 	 */
	bCreateNodeInstance = true;
}

EBTNodeResult::Type UMetropiaBTTask_EnemyTryAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* aiController = OwnerComp.GetAIOwner();
	if (!aiController)
	{
		return EBTNodeResult::Failed;
	}

	AMetropiaEnemyCharacterBase* enemy = Cast<AMetropiaEnemyCharacterBase>(aiController->GetPawn());

	if (!enemy)
	{
		return EBTNodeResult::Failed;
	}

	UBlackboardComponent* blackboardComp = OwnerComp.GetBlackboardComponent();

	if (!blackboardComp)
	{
		return EBTNodeResult::Failed;
	}

	UObject* targetObject = blackboardComp->GetValueAsObject(targetActorKey.SelectedKeyName);
	AActor* targetActor = Cast<AActor>(targetObject);
	if (!targetActor)
	{
		return EBTNodeResult::Failed;
	}

	UAbilitySystemComponent* abilitySystemComp = enemy->GetAbilitySystemComponent();
	if (!abilitySystemComp)
	{
		return EBTNodeResult::Failed;
	}

	// Ability를 실행하기 전에 이번에 실행할 정확한 SpecHandle을 먼저 찾는다.
	FGameplayAbilitySpecHandle attackAbilityHandle;

	if (!enemy->FindAttackAbilityHandle(attackAbilityTag, attackAbilityHandle))
	{
		return EBTNodeResult::Failed;
	}

	// Task의 실행 상태를 저장한다.
	cachedOwnerComp = &OwnerComp;
	cachedAbilitySystemComp = abilitySystemComp;
	activeAbilityHandle = attackAbilityHandle;

	// 즉시 종료되는 Ability도 감지할 수 있도록 Ability 실행 전에 delegate를 등록한다.
	abilityEndedDelegateHandle = abilitySystemComp->OnAbilityEnded.AddUObject(
			this,
			&UMetropiaBTTask_EnemyTryAttack::OnAbilityEnded);

	// 활성화 도중 동기 종료를 구분하기 위한 상태 초기화
	bSynchronousEndReceived = false;
	
	bWaitingForExecuteReturn = true; // InProgress를 반환하기 전 구간임을 표시
	const bool bActivated = enemy->TryAttack(targetActor, attackAbilityHandle);
	bWaitingForExecuteReturn = false;

	if (!bActivated)
	{
		UnbindAbilityEndedDelegate();
		ResetTaskState();

		return EBTNodeResult::Failed;
	}
	
	// OnAbilityEnded가 기록해 둔 결과를 여기서 직접 반환한다.
	if (bSynchronousEndReceived) 
	{
		const EBTNodeResult::Type result = synchronousTaskResult;

		UnbindAbilityEndedDelegate();
		ResetTaskState();

		return result;
	}

	// Ability가 비동기로 종료되면 OnAbilityEnded에서 FinishLatentTask로 완료 처리한다.
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UMetropiaBTTask_EnemyTryAttack::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UAbilitySystemComponent* abilitySystemComp = cachedAbilitySystemComp.Get();

	/*
	 * CancelAbilityHandle()로 인해 OnAbilityEnded가 호출될 수 있으므로
	 * delegate를 먼저 해제한다.
	 */
	UnbindAbilityEndedDelegate();

	if (abilitySystemComp && activeAbilityHandle.IsValid())
	{
		abilitySystemComp->CancelAbilityHandle(activeAbilityHandle);
	}

	ResetTaskState();

	return EBTNodeResult::Aborted;
}

void UMetropiaBTTask_EnemyTryAttack::OnAbilityEnded(const FAbilityEndedData& EndedData)
{
	// 실행한 어빌리티인지 검사
	if (EndedData.AbilitySpecHandle != activeAbilityHandle)
	{
		return;
	}
	
	// 공격 취소는 Failed, 정상 공격 종료는 Succeeded로 처리한다.
	const EBTNodeResult::Type taskResult = EndedData.bWasCancelled
											? EBTNodeResult::Failed
											: EBTNodeResult::Succeeded;
	
	// 결과만 기록하고 정리는 ExecuteTask가 처리한다.
	if (bWaitingForExecuteReturn)
	{
		bSynchronousEndReceived = true;
		synchronousTaskResult = taskResult;

		return;
	}

	UBehaviorTreeComponent* ownerComp = cachedOwnerComp.Get();

	// Task 종료 전에 델리게이트와 상태 초기화
	UnbindAbilityEndedDelegate();
	ResetTaskState();

	if (ownerComp)
	{
		FinishLatentTask(*ownerComp,taskResult);
	}
}

void UMetropiaBTTask_EnemyTryAttack::UnbindAbilityEndedDelegate()
{
	UAbilitySystemComponent* abilitySystemComp = cachedAbilitySystemComp.Get();

	if (abilitySystemComp && abilityEndedDelegateHandle.IsValid())
	{
		abilitySystemComp->OnAbilityEnded.Remove(abilityEndedDelegateHandle);
	}

	abilityEndedDelegateHandle.Reset();
}

void UMetropiaBTTask_EnemyTryAttack::ResetTaskState()
{
	cachedOwnerComp.Reset();
	cachedAbilitySystemComp.Reset();

	activeAbilityHandle = FGameplayAbilitySpecHandle();
}
