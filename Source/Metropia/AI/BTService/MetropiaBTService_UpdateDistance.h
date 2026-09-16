#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_BlackboardBase.h"
#include "MetropiaBTService_UpdateDistance.generated.h"

/**
 * @brief key 액터와 거리를 갱신하는 Service 노드
 * @authors 이성호
 * @details AMetropiaCharacter들 중 가장 가까운 범위에 있는 캐릭터를 확인한다.
 *			[260709] TargetVector는 현재 Target의 위치를 갱신한다.
 */
UCLASS()
class METROPIA_API UMetropiaBTService_UpdateDistance : public UBTService_BlackboardBase
{
	GENERATED_BODY()
	
public:
	UMetropiaBTService_UpdateDistance();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	
	UPROPERTY(EditAnywhere, Category = "Data")
	FBlackboardKeySelector TargetFloat;
	
	UPROPERTY(EditAnywhere, Category = "Data")
	FBlackboardKeySelector TargetVector;
};