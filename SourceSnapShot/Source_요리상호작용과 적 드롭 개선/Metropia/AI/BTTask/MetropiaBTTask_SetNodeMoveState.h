#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "Metropia/Enemy/MetropiaEnemyDatas.h"
#include "MetropiaBTTask_SetNodeMoveState.generated.h"

/**
 * @brief RivalPlayerEnemy의 NodeMoveState 값을 변경시키는 Task 클래스
 * @authors 이성호
 * @details 상태 변경만 처리한다, Aicontroller 내부에서 blakcboard 값도 같이 변경하고 있다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_SetNodeMoveState : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
	
public:
	UMetropiaBTTask_SetNodeMoveState();
	
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	ENodeMoveState CurrentState;
};
