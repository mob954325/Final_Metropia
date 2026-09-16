#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTService_EnemySetSpeed.generated.h"

/**
 * @brief 적 캐릭터 스피드를 조절하는 Service 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaBTService_EnemySetSpeed : public UBTService
{
	GENERATED_BODY()
public:
	UMetropiaBTService_EnemySetSpeed();
	
protected:
	virtual void OnBecomeRelevant(
		UBehaviorTreeComponent& OwnerComp,
		uint8* NodeMemory
	) override;
	
private:
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector targetActorKey;
	
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	float speed = 100;
};
