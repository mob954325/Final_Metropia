/*
* [261027] 배경 손님 에이전트용 Detour Crowd AI 컨트롤러 추가
* [261027] 별도 에이전트 폰을 없애고 워커(AMetropiaAmbientWalkerActor)가 직접 에이전트가 되도록 알림 대상을 워커로 변경
* @date 2026-10-27
*/

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MetropiaAmbientAgentController.generated.h"

class AMetropiaAmbientWalkerActor;

// Detour Crowd의 회피 품질. 높을수록 서로를 더 정확히 피하지만 비용이 든다.
UENUM(BlueprintType)
enum class EMetropiaAmbientAvoidanceQuality : uint8
{
	Low,
	Medium,
	Good,
	High
};

/**
 * @brief 배경 손님 에이전트의 Detour Crowd 설정 묶음
 */
USTRUCT(BlueprintType)
struct FMetropiaAmbientCrowdSettings
{
	GENERATED_BODY()

	// 회피 품질
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd")
	EMetropiaAmbientAvoidanceQuality AvoidanceQuality = EMetropiaAmbientAvoidanceQuality::Good;

	// 다른 에이전트와 벌어지려는 힘. 클수록 서로 더 멀리 떨어져 걷는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="0.0"))
	float SeparationWeight = 2.f;

	// 이 거리(cm) 안의 다른 에이전트와 벽을 회피 대상으로 본다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="0.0", Units="cm"))
	float CollisionQueryRange = 300.f;

	// 경유 지점에 이 거리(cm) 안으로 들어오면 도착으로 본다. 너무 작으면 지점 앞에서 서성일 수 있다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="1.0", Units="cm"))
	float AcceptanceRadius = 60.f;
};

// 한 구간 이동이 끝났을 때 알린다. bSuccess가 false면 막히거나 중단된 것이다.
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnAmbientAgentLegFinished, AMetropiaAmbientWalkerActor* /*Walker*/, bool /*bSuccess*/);

/**
 * @brief 배경 손님(AMetropiaAmbientWalkerActor)을 Detour Crowd로 움직이는 컨트롤러
 * @details PathFollowingComponent를 UCrowdFollowingComponent로 바꿔 같은 Crowd 에이전트끼리 서로 피하며 네비메시 위를 걷게 한다.
 *			실제 손님(AMetropiaCustomerAIController)은 Crowd 에이전트가 아니므로 이 회피의 대상이 아니다.
 */
UCLASS()
class METROPIA_API AMetropiaAmbientAgentController : public AAIController
{
	GENERATED_BODY()

public:
	AMetropiaAmbientAgentController(const FObjectInitializer& ObjectInitializer);

	// Crowd 컴포넌트에 회피 설정을 적용한다. PathFollowingComponent가 Crowd 컴포넌트가 아니면 경고만 남긴다.
	void ApplyCrowdSettings(const FMetropiaAmbientCrowdSettings& Settings);

	// Destination까지 네비메시 경로로 이동을 요청한다. 요청 자체가 실패(경로 없음, 네비게이션 없음)하면 false.
	// 이미 도착해 있으면 true이며 완료 알림이 바로 올 수 있다.
	bool MoveToWaypoint(const FVector& Destination, float AcceptanceRadius);

	FOnAmbientAgentLegFinished OnLegFinished;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	UFUNCTION()
	void HandleMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result);
};
