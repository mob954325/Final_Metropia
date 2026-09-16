#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Decorators/BTDecorator_BlackboardBase.h"
#include "Metropia/AI/MetropiaEnemyAIDatas.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTDecorator_CheckAttackDistanceToPlayer.generated.h"

/**
 * @brief 플레이어와 거리 측정하는 BTTask
 * @authors 이성호
 * @details AMetropiaCharacter들 중 가장 가까운 범위에 있는 캐릭터를 확인한다.
 */
UCLASS()
class METROPIA_API UMetropiaBTDecorator_CheckAttackDistanceToPlayer : public UBTDecorator_BlackboardBase
{
	GENERATED_BODY()
	
public:
	UMetropiaBTDecorator_CheckAttackDistanceToPlayer();

protected:
	virtual bool CalculateRawConditionValue(
		UBehaviorTreeComponent& OwnerComp,
		uint8* NodeMemory
	) const override;

protected:		
	UPROPERTY(EditAnywhere, Category = "Condition")
	EComparisonOperator TargetCondition = EComparisonOperator::LessEqualThan;
};