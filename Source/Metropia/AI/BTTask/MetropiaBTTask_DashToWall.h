#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_DashToWall.generated.h"

/**
 * @brief 벽까지 돌진하는 테스크 노드
 * @author 이성호
 * @details 사용자가 AMetropiaEnemyWildBoar일 때만 동작합니다.
 *			AMetropiaEnemyWildBoar의 StartRush와 StopRush를 호출합니다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_DashToWall : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_DashToWall();
	
protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	
private:
	bool CheckWall(ACharacter* Enemy, FHitResult& OutHit) const;
	
	UPROPERTY(EditAnywhere, Category="Rush")
	float WallCheckDistance = 100.f; // 벽 체크 범위
	
	UPROPERTY(EditAnywhere, Category="Rush")
	FName WallTagName = TEXT("Wall"); // 벽인지 구별할 태그 이름	
};
