#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_RotateToTarget.generated.h"

/**
 * @brief 적 주위로 빙글빙글 도는 Task
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_RotateToTarget : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_RotateToTarget();
	
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetKey;

	UPROPERTY(EditAnywhere, Category = "Orbit")
	float OrbitRadius = 500.0f;

	UPROPERTY(EditAnywhere, Category = "Orbit")
	float RadiusCorrectionStrength = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Orbit")
	float MoveDirection = 1.0f;
};
