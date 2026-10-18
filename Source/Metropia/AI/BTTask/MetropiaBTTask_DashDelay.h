#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "MetropiaBTTask_DashDelay.generated.h"

class ACharacter;

/**
 * @brief 돌진 전 대기하면서 돌진 범위(직선 예고선)를 표시하는 테스크 노드
 * @author 이성호
 * @details 사용자가 AMetropiaEnemyWildBoar일 때만 동작합니다.
 *			DashToWall 바로 앞에 배치하며, RushDelay(WildBoar) 동안 돼지 정면으로 벽까지 예고선을 늘린 뒤
 *			예고선을 지우고 성공으로 끝납니다. 돌진 자체는 DashToWall이 담당합니다.
 *			RushDelay가 0이면 예고 없이 바로 성공합니다.
 *
 *			벽 판정 값(WallCheckDistance, WallTagName)은 DashToWall과 같은 값으로 맞춰야 예고선 길이가 일치합니다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_DashDelay : public UBTTaskNode
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_DashDelay();

	virtual uint16 GetInstanceMemorySize() const override;

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:
	// 정면으로 돌진했을 때 멈추는 지점까지의 거리. 벽이 없으면 MaxWarningLength.
	float CalculateRushLength(const ACharacter* Enemy) const;

	// DashToWall의 WallCheckDistance와 같은 값 (벽 앞에서 멈추는 거리)
	UPROPERTY(EditAnywhere, Category="Rush")
	float WallCheckDistance = 100.f;

	// DashToWall의 WallTagName과 같은 값
	UPROPERTY(EditAnywhere, Category="Rush")
	FName WallTagName = TEXT("Wall");

	// 벽이 감지되지 않을 때 예고선의 최대 길이
	UPROPERTY(EditAnywhere, Category="Rush", meta=(ClampMin="0.0"))
	float MaxWarningLength = 3000.f;
};
