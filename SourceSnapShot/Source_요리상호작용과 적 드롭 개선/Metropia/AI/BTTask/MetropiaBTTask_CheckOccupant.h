#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "Metropia/AI/MetropiaEnemyAIDatas.h"
#include "Metropia/Enemy/MetropiaEnemyDatas.h"
#include "MetropiaBTTask_CheckOccupant.generated.h"

/**
 * @brief 플랫폼의 점유 액터 개수 확인하는 Task 클래스
 * @author 이성호
 * @details 현재 맥터의 currentLocation의 데이터를 이용해 점유하는 인원을 확인하고 상태를 전환한다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_CheckOccupant : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
	
public:
	UMetropiaBTTask_CheckOccupant();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data")
	EComparisonOperator targetCondition;
	
	// 확인할 액터 개수로 해당 개수로 비교함.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data")
	int32 checkActorNum = 0;	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data")
	ENodeMoveState targetState;
};
