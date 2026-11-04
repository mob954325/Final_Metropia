#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_Jump.generated.h"

class AMetropiaEnemyMimicChest;
struct FHitResult;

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
	
	// 미믹은 지상 경로를 따라 수평 이동하고 다른 적은 기존 직선 이동을 유지한다.
	UPROPERTY(EditAnywhere, Category = "Jump|Navigation")
	bool bUseNavigationForMimic = true;

	UPROPERTY(EditAnywhere, Category = "Jump|Navigation", meta = (ClampMin = "0.01"))
	float NavigationUpdateInterval = 0.15f;

	UPROPERTY(EditAnywhere, Category = "Jump|Navigation", meta = (ClampMin = "1.0"))
	float NavigationProjectionExtent = 150.f;

	// 선택하면 예고 전까지 플레이어 위치를 추적한다. 미선택 시 기존 벡터 키를 사용한다.
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector NavigationTargetActorKey;

	// 하강 막바지에 저스트 회피 판정 창을 연다. 점프 착지 피해가 있는 적(미믹)만 켠다.
	// 점프는 몽타주를 쓰지 않아 노티파이로 창을 열 수 없으므로 여기서 직접 연다.
	UPROPERTY(EditAnywhere, Category = "Jump|JustDodge")
	bool bOpenJustDodgeWindow = false;

	// 착지 직전 몇 초 동안 창을 열 것인가. 하강 시간(FallTime)보다 길게 잡아도 FallTime으로 잘린다.
	// 저스트로 흘린 적의 타격을 무시해 주는 시간(DodgedAttackerGraceDuration, 0.8초)보다 짧아야 한다.
	// 길면 일찍 구른 플레이어는 착지 전에 유예가 끝나 피해를 맞는다.
	UPROPERTY(EditAnywhere, Category = "Jump|JustDodge",
		meta = (ClampMin = "0.05", EditCondition = "bOpenJustDodgeWindow"))
	float JustDodgeWindowDuration = 0.3f;

	// 이 거리 안의 플레이어에게만 창을 연다.
	UPROPERTY(EditAnywhere, Category = "Jump|JustDodge",
		meta = (ClampMin = "100.0", EditCondition = "bOpenJustDodgeWindow"))
	float JustDodgeMaxDistance = 1200.f;

private:
	// 태스크를 AI별로 인스턴싱하므로 경로 배열이 다른 미믹과 공유되지 않는다.
	UPROPERTY(Transient)
	TArray<FVector> JumpPathPoints;

	bool UpdateNavigationPath(APawn* Pawn, const FVector& Goal, uint8* NodeMemory);
	void FinishJump(UBehaviorTreeComponent& OwnerComp, APawn* Pawn, uint8* NodeMemory, EBTNodeResult::Type Result);
	void RestoreMovementMode(APawn* Pawn, uint8* NodeMemory);
	void CloseJustDodgeWindow(APawn* Pawn) const;
	void PlayLandingEffects(AMetropiaEnemyMimicChest* Mimic, const FHitResult& LandingHit) const;
	bool CheckGround(APawn* Pawn, FHitResult& OutHit);
	bool GetGroundLocation(AActor* Owner, const FVector& TargetLocation, FVector& OutGroundLocation) const;
};
