#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "GameplayTagContainer.h"
#include "MetropiaBTTask_EnemyTryAttack.generated.h"

class UAbilitySystemComponent;
struct FAbilityEndedData;
/**
 * @brief 적 캐릭터 공격 시도하는 task class
 * @author 이성호
 * @details 실행한 ASC를 찾아서 실행중인 어빌리티를 캐싱한다.
 *			그리고 어빌리티 실행 종료 시 Success를 반환한다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_EnemyTryAttack : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_EnemyTryAttack();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:
	/** ASC에서 Ability 종료 시 호출된다. */
	void OnAbilityEnded(const FAbilityEndedData& EndedData);

	/** OnAbilityEnded delegate를 해제한다. */
	void UnbindAbilityEndedDelegate();

	/** Task 실행 상태를 초기화한다. */
	void ResetTaskState();

protected:
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector targetActorKey;

	UPROPERTY(EditAnywhere, Category = "Attack")
	FGameplayTag attackAbilityTag;

private:
	/** 현재 Task를 실행 중인 BehaviorTreeComponent */
	TWeakObjectPtr<UBehaviorTreeComponent> cachedOwnerComp;

	/** 공격 Ability를 실행한 ASC */
	TWeakObjectPtr<UAbilitySystemComponent> cachedAbilitySystemComp;

	/** 이번 Task에서 실행한 공격 Ability의 SpecHandle */
	FGameplayAbilitySpecHandle activeAbilityHandle;

	/** OnAbilityEnded 해제에 사용하는 delegate handle */
	FDelegateHandle abilityEndedDelegateHandle;

	/**
	 * ExecuteTask가 아직 InProgress를 반환하기 전(=Ability 활성화 진행 중)인지 여부.
	 * 이 구간에 Ability가 동기적으로 종료되면 FinishLatentTask를 호출할 수 없다.
	 */
	bool bWaitingForExecuteReturn = false;

	/** 활성화 도중 Ability가 동기적으로 종료되었는지 여부 */
	bool bSynchronousEndReceived = false;

	/** 동기 종료 시 ExecuteTask가 직접 반환할 결과 */
	EBTNodeResult::Type synchronousTaskResult = EBTNodeResult::Succeeded;
};
