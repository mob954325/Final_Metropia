#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_SineApproach.generated.h"

/**
 * @brief 목표 지점까지 사인파 곡선을 그리며 접근하는 task 클래스
 * @details 이동 방향에 수직인 성분에 사인파 오프셋을 더해 지그재그 비행 경로를 만든다.
 *			기준 속도는 ApproachSpeed이며, DashToTarget과 동일하게 매 틱 AddActorWorldOffset으로 이동한다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_SineApproach : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UMetropiaBTTask_SineApproach();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override;

	float GetDistanceToPlayer(UBlackboardComponent* blackBoard) const;
	
	// 목표 방향으로의 접근 속도 (유닛/초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SineApproach")
	float ApproachSpeed = 250.f;

	// 좌우 사인파 진폭 (유닛)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SineApproach")
	float Amplitude = 150.f;

	// 사인파 주파수 (초당 진동 횟수)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SineApproach")
	float Frequency = 1.f;

	// 목표 도착 인정 거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SineApproach")
	float ReachDistance = 100.f;

	// 최대 접근 시간(초). 이 시간이 지나면 안전장치로 강제 종료.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SineApproach")
	float MaxApproachTime = 6.f;
	
	// NavMesh 경로를 다시 계산하는 주기
	UPROPERTY(EditAnywhere, Category = "Sine Approach|Navigation")
	float MoveRequestInterval = 0.15f;

	// Sine 목표점을 NavMesh에 투영할 때 검색할 범위
	UPROPERTY(EditAnywhere, Category = "Sine Approach|Navigation")
	float NavigationProjectionExtent = 150.f;

	// 접근할 목표 위치가 저장된 Blackboard 벡터 키
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetLocationKey;
	
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector DistanceKey;
};
