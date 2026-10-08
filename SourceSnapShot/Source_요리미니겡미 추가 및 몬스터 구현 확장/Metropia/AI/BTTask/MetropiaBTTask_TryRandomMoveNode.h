#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_TryRandomMoveNode.generated.h"

/**
 * @brief 노드 랜덤 이동을 시도하는 Task 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_TryRandomMoveNode : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_TryRandomMoveNode();
	
protected:
	virtual EBTNodeResult::Type ExecuteTask(
		UBehaviorTreeComponent& OwnerComp,
		uint8* NodeMemory) override;
};
