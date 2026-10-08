#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_DashToTarget.generated.h"

/**
 * @brief 위치로 돌격하는 task 클래스
 * @author 이성호
 * @details 돌진 속도는 DashDistance / MaxDashTime 입니다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_DashToTarget : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_DashToTarget();
	
protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual uint16 GetInstanceMemorySize() const override;

	// 돌진 속도 (유닛/초). 기준값은 DashDistance / MaxDashTime.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash")
	float DashSpeed = 600.f;

	// 돌진 거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash")
	float DashDistance = 600.f;

	// 최대 돌진 시간(초). 이 시간이 지나면 안전장치로 강제 종료.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash")
	float MaxDashTime = 1.f;

	// 목표 도착 인정 거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash")
	float ReachDistance = 100.f;

	// 충돌 최대 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash")
	float StuckTimeLimit = 0.3f;

	// 막힘 판정 비율(0~1). 이번 틱 기대 이동량 대비 실제 이동량이 이 비율 미만이면 막힌 것으로 간주.
	// 고정 거리 대신 기대 이동량 대비 비율을 사용해 속도/프레임레이트에 무관하게 동작.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash")
	float StuckMoveRatio = 0.5f;

	// 돌진 할 공격 위치
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blackboard")
	FBlackboardKeySelector TargetLocationKey;
};
