#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_Jump.generated.h"

class AMetropiaEnemyMimicChest;

/**
 * @brief Z축을 상승시켜 점프를 하는 테스크
 * @author 이성호
 * @details 블랙보드 키의 위치 값을 목표로 점프를 시도한다. 
 * 
 *			[260921]
 *			기존 시간 기준으로 착지했던걸 레이를 찍어서 실제 내려갈 지점을 찾은 뒤 낙하를 시작한다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_Jump : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_Jump();
	
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override;
	
	// 지면에서 최고점까지 도달하는 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump", meta = (ClampMin = "0.0"))
	float RiseTime = 2.f;
	
	// 체공 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump", meta = (ClampMin = "0.0"))
	float JumpDuration = 1.f;
	
	// 최고점에서 지면까지 걸리는 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump", meta = (ClampMin = "0.0"))
	float FallTime = 2.f;
	
	// 최고점 높이 (실제 이동할 z값)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump", meta = (ClampMin = "0.0"))
	float MaxHeight = 50.f;

	// 블랙보드 목표 지점보다 덜 이동할 수평 거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump", meta = (ClampMin = "0.0"))
	float LandingOffset = 120.f;

	// 점프 중 이동할 X/Y 목표 위치
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blackboard")
	FBlackboardKeySelector TargetLocationKey;
	
private:
	void RestoreMovementMode(APawn* Pawn, uint8* NodeMemory);
	void PlayLandingEffects(AMetropiaEnemyMimicChest* Mimic, const FHitResult& LandingHit) const;
	bool CheckGround(APawn* Pawn, FHitResult& OutHit);
	bool GetGroundLocation(AActor* Owner, const FVector& TargetLocation, FVector& OutGroundLocation) const;
};
