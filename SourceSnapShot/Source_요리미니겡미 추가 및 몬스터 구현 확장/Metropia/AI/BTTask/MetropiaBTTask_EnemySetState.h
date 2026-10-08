#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "Metropia/Enemy/MetropiaEnemyDatas.h"
#include "MetropiaBTTask_EnemySetState.generated.h"

/**
 * @brief EnemyChracterBase의 State 변경 BTTask 클래스
 * @authors 이성호
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_EnemySetState : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_EnemySetState();
	
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	EEnemyState CurrentState;	
};
