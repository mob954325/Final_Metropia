#include "MetropiaBTTask_ActivateAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "GameFramework/Pawn.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"

UMetropiaBTTask_ActivateAbility::UMetropiaBTTask_ActivateAbility()
{
	NodeName = TEXT("Activate Ability");

	/*
	 * cachedOwnerComp, activeAbilityHandle 등의 멤버 변수를
	 * AI마다 별도로 저장하기 위해 Task 인스턴스를 생성한다.
	 */
	bCreateNodeInstance = true;
}

EBTNodeResult::Type UMetropiaBTTask_ActivateAbility::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* aiController = OwnerComp.GetAIOwner();
	if (!aiController)
	{
		return EBTNodeResult::Failed;
	}

	APawn* pawn = aiController->GetPawn();
	if (!pawn)
	{
		return EBTNodeResult::Failed;
	}

	UAbilitySystemComponent* abilitySystemComp = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(pawn);
	if (!abilitySystemComp)
	{
		return EBTNodeResult::Failed;
	}

	// 하위 클래스가 조건 검사/핸들 조회/활성화에 사용할 수 있도록 먼저 캐싱한다.
	cachedOwnerComp = &OwnerComp;
	cachedPawn = pawn;
	cachedAbilitySystemComp = abilitySystemComp;

	// 실행할 어빌리티의 정확한 SpecHandle을 확정한다.
	if (!ResolveAbilityHandle() || !activeAbilityHandle.IsValid())
	{
		ResetTaskState();

		return EBTNodeResult::Failed;
	}

	// 활성화 전 조건 검사(타겟 유효성/사거리/쿨다운 등)는 하위 클래스가 담당한다.
	if (!CanActivate())
	{
		ResetTaskState();

		return EBTNodeResult::Failed;
	}

	// 즉시 종료되는 Ability도 감지할 수 있도록 Ability 실행 전에 delegate를 등록한다.
	abilityEndedDelegateHandle = abilitySystemComp->OnAbilityEnded.AddUObject(
			this,
			&UMetropiaBTTask_ActivateAbility::OnAbilityEnded);

	// 활성화 도중 동기 종료를 구분하기 위한 상태 초기화
	bSynchronousEndReceived = false;

	bWaitingForExecuteReturn = true; // InProgress를 반환하기 전 구간임을 표시
	const bool bActivated = ActivateAbility();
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

/**
 * @brief 어빌리티 활성화 전에 검사할 조건.
 * @author 이성호
 * @return 활성화 가능하면 true. false면 Task는 Failed로 종료된다.
 */
bool UMetropiaBTTask_ActivateAbility::CanActivate()
{
	return true;
}

/**
 * @brief activeAbilityHandle을 실제로 활성화한다.
 *		  기본 구현은 캐싱한 ASC로 TryActivateAbility를 호출한다.
 * @author 이성호
 * @return 활성화 성공 여부.
 */
bool UMetropiaBTTask_ActivateAbility::ActivateAbility()
{
	UAbilitySystemComponent* abilitySystemComp = cachedAbilitySystemComp.Get();
	if (!abilitySystemComp || !activeAbilityHandle.IsValid())
	{
		return false;
	}

	return abilitySystemComp->TryActivateAbility(activeAbilityHandle);
}

EBTNodeResult::Type UMetropiaBTTask_ActivateAbility::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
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

/**
 * @brief 실행할 어빌리티의 SpecHandle을 찾아 activeAbilityHandle에 채운다.
 * @author 이성호
 * @return 유효한 핸들을 찾으면 true. false면 Task는 Failed로 종료된다.
 */
bool UMetropiaBTTask_ActivateAbility::ResolveAbilityHandle()
{
	// .. 
	AMetropiaEnemyCharacterBase* enemy = Cast<AMetropiaEnemyCharacterBase>(cachedPawn.Get());
	if (!enemy)
	{
		return false;
	}

	// Ability를 실행하기 전에 이번에 실행할 정확한 SpecHandle을 먼저 찾는다.
	return enemy->FindAttackAbilityHandle(abilityTag, activeAbilityHandle);
}

/**
 * @brief ASC에서 Ability 종료 시 호출된다. 
 */
void UMetropiaBTTask_ActivateAbility::OnAbilityEnded(const FAbilityEndedData& EndedData)
{
	// 실행한 어빌리티인지 검사
	if (EndedData.AbilitySpecHandle != activeAbilityHandle)
	{
		return;
	}

	// 어빌리티 취소는 Failed, 정상 종료는 Succeeded로 처리한다.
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
		FinishLatentTask(*ownerComp, taskResult);
	}
}

/**
 * @brief OnAbilityEnded delegate를 해제한다.
 * @author 이성호
 */
void UMetropiaBTTask_ActivateAbility::UnbindAbilityEndedDelegate()
{
	UAbilitySystemComponent* abilitySystemComp = cachedAbilitySystemComp.Get();

	if (abilitySystemComp && abilityEndedDelegateHandle.IsValid())
	{
		abilitySystemComp->OnAbilityEnded.Remove(abilityEndedDelegateHandle);
	}

	abilityEndedDelegateHandle.Reset();
}

/**
 * @brief Task 실행 상태를 초기화한다. 하위 클래스는 Super 호출 후 자신의 캐시도 초기화한다.
 * @author 이성호
 */
void UMetropiaBTTask_ActivateAbility::ResetTaskState()
{
	cachedOwnerComp.Reset();
	cachedPawn.Reset();
	cachedAbilitySystemComp.Reset();

	activeAbilityHandle = FGameplayAbilitySpecHandle();
}
