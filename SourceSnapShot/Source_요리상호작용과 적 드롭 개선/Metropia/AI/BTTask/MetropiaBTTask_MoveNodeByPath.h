#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "Metropia/Enemy/MetropiaEnemyDatas.h"
#include "MetropiaBTTask_MoveNodeByPath.generated.h"

/**
 * @brief 이동 경로에 따라서 노드를 이동하는 함수 
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_MoveNodeByPath : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
	
public:
	UMetropiaBTTask_MoveNodeByPath();
	
	virtual EBTNodeResult::Type ExecuteTask(
		UBehaviorTreeComponent& OwnerComp,
		uint8* NodeMemory
	) override;
	
protected:
	bool HasEnoughActorsOnCurrentPlatform(const FSubwayLocationData& currentLocationData);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node Move")
	ENodeMoveState EncounterState;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node Move")
	ENodeMoveState NonEncounterState;
};
