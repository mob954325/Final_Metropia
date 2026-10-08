#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_ActivateAbility.generated.h"

class UAbilitySystemComponent;
class UBehaviorTreeComponent;
class APawn;
struct FAbilityEndedData;

/**
 * @brief AbilitySetupComponent에서 등록한 어빌리티를 실행하는 기본 클래스
 * @author 이성호
 * @details 어빌리티 실행의 공용 수명주기를 담당한다.
 *			(ASC/SpecHandle 캐싱, OnAbilityEnded 델리게이트 기반 동기/비동기 종료 처리,
 *			 Abort 시 CancelAbilityHandle 처리)
 *			어빌리티를 "어떻게 찾을지"(ResolveAbilityHandle),
 *			"실행 전 조건은 무엇인지"(CanActivate),
 *			"어떻게 활성화할지"(ActivateAbility)만 하위 클래스가 재정의한다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_ActivateAbility : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_ActivateAbility();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
	virtual bool ResolveAbilityHandle();
	virtual bool CanActivate();
	virtual bool ActivateAbility();
	
	virtual void ResetTaskState();	
	void OnAbilityEnded(const FAbilityEndedData& EndedData);
	void UnbindAbilityEndedDelegate();

protected:
	// 현재 Task를 실행 중인 BehaviorTreeComponent
	TWeakObjectPtr<UBehaviorTreeComponent> cachedOwnerComp;

	// Task를 실행한 Pawn (하위 클래스의 핸들 조회/활성화에 사용)
	TWeakObjectPtr<APawn> cachedPawn;

	// Ability를 실행한 ASC
	TWeakObjectPtr<UAbilitySystemComponent> cachedAbilitySystemComp;

	// 이번 Task에서 실행한 Ability의 SpecHandle
	FGameplayAbilitySpecHandle activeAbilityHandle;
	
	// 조회할 태그
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FGameplayTag abilityTag;

private:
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
