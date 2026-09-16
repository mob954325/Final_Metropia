#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_ChaseForDuration.generated.h"

/**
 * @brief Duration 시간동안 추적하는 테스크
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_ChaseForDuration : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:	
	UMetropiaBTTask_ChaseForDuration();
	
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data", meta = (ClampMin = "0.0"))	
	float Duration = 3.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data")
	FBlackboardKeySelector TargetKey;
};
