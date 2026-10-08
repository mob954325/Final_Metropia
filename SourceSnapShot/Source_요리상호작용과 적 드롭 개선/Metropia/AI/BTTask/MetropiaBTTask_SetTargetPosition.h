#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_SetTargetPosition.generated.h"

/**
 * @brief 엑터 키를 가지고 Location값을 갱신하는 task 노드
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_SetTargetPosition : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UMetropiaBTTask_SetTargetPosition();

protected:
	/**
	 * 위치를 가져올 대상 Actor Blackboard Key
	 */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector ActorKey;

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
};