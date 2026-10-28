/*
* [261027] 배경 손님 에이전트용 Detour Crowd AI 컨트롤러 추가
* [261027] 별도 에이전트 폰을 없애고 워커(AMetropiaAmbientWalkerActor)가 직접 에이전트가 되도록 알림 대상을 워커로 변경
* @date 2026-10-27
*/

#include "MetropiaAmbientAgentController.h"

#include "Navigation/CrowdFollowingComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "Metropia/Actor/Cooking/MetropiaAmbientWalkerActor.h"

AMetropiaAmbientAgentController::AMetropiaAmbientAgentController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UCrowdFollowingComponent>(TEXT("PathFollowingComponent")))
{
}

void AMetropiaAmbientAgentController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ReceiveMoveCompleted.AddUniqueDynamic(this, &ThisClass::HandleMoveCompleted);
}

void AMetropiaAmbientAgentController::OnUnPossess()
{
	Super::OnUnPossess();
	ReceiveMoveCompleted.RemoveDynamic(this, &ThisClass::HandleMoveCompleted);
}

void AMetropiaAmbientAgentController::ApplyCrowdSettings(const FMetropiaAmbientCrowdSettings& Settings)
{
	UCrowdFollowingComponent* CrowdComponent = Cast<UCrowdFollowingComponent>(GetPathFollowingComponent());
	if (!IsValid(CrowdComponent))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("MetropiaAmbientAgentController : PathFollowingComponent is not a CrowdFollowingComponent, avoidance is disabled. Controller=%s"),
			*GetNameSafe(this));
		return;
	}

	ECrowdAvoidanceQuality::Type Quality = ECrowdAvoidanceQuality::Good;
	switch (Settings.AvoidanceQuality)
	{
	case EMetropiaAmbientAvoidanceQuality::Low:
		Quality = ECrowdAvoidanceQuality::Low;
		break;
	case EMetropiaAmbientAvoidanceQuality::Medium:
		Quality = ECrowdAvoidanceQuality::Medium;
		break;
	case EMetropiaAmbientAvoidanceQuality::High:
		Quality = ECrowdAvoidanceQuality::High;
		break;
	default:
		break;
	}

	CrowdComponent->SetCrowdAvoidanceQuality(Quality);
	CrowdComponent->SetCrowdSeparation(true);
	CrowdComponent->SetCrowdSeparationWeight(Settings.SeparationWeight);
	CrowdComponent->SetCrowdCollisionQueryRange(Settings.CollisionQueryRange);
	// 경유 지점에서 속도가 줄었다 다시 붙으면 걸음이 끊겨 보이므로 목표 앞 감속을 끈다.
	CrowdComponent->SetCrowdSlowdownAtGoal(false);
}

bool AMetropiaAmbientAgentController::MoveToWaypoint(const FVector& Destination, float AcceptanceRadius)
{
	// 걷는 방향은 이동 방향을 따라야 하므로 스트레이프는 끄고, 목적지가 네비메시 밖이면 가장 가까운 네비메시 점으로 옮긴다.
	const EPathFollowingRequestResult::Type Result = MoveToLocation(
		Destination, AcceptanceRadius, /*bStopOnOverlap*/ true, /*bUsePathfinding*/ true,
		/*bProjectDestinationToNavigation*/ true, /*bCanStrafe*/ false);
	return Result != EPathFollowingRequestResult::Failed;
}

void AMetropiaAmbientAgentController::HandleMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result)
{
	if (AMetropiaAmbientWalkerActor* Walker = Cast<AMetropiaAmbientWalkerActor>(GetPawn()))
	{
		OnLegFinished.Broadcast(Walker, Result == EPathFollowingResult::Success);
	}
}
