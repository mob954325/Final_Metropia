#include "MetropiaBTTask_DashDelay.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Metropia/Enemy/MetropiaEnemyWildBoar.h"

namespace
{
	struct FMetropiaDashDelayMemory
	{
		float ElapsedTime = 0.f;
	};
}

UMetropiaBTTask_DashDelay::UMetropiaBTTask_DashDelay()
{
	NodeName = TEXT("Dash delay");

	bNotifyTick = true;
}

uint16 UMetropiaBTTask_DashDelay::GetInstanceMemorySize() const
{
	return sizeof(FMetropiaDashDelayMemory);
}

EBTNodeResult::Type UMetropiaBTTask_DashDelay::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		return EBTNodeResult::Failed;
	}

	AMetropiaEnemyWildBoar* WildBoar = Cast<AMetropiaEnemyWildBoar>(AIController->GetPawn());
	if (!WildBoar)
	{
		return EBTNodeResult::Failed;
	}

	FMetropiaDashDelayMemory* DelayMemory = reinterpret_cast<FMetropiaDashDelayMemory*>(NodeMemory);
	DelayMemory->ElapsedTime = 0.f;

	// 대기 시간이 없으면 예고 없이 바로 돌진으로 넘어간다.
	const float Delay = WildBoar->GetRushDelay();
	if (Delay <= KINDA_SMALL_NUMBER)
	{
		return EBTNodeResult::Succeeded;
	}

	WildBoar->StartRushWarning(
		WildBoar->GetActorForwardVector(),
		CalculateRushLength(WildBoar),
		Delay);

	return EBTNodeResult::InProgress;
}

void UMetropiaBTTask_DashDelay::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	AMetropiaEnemyWildBoar* WildBoar = AIController ? Cast<AMetropiaEnemyWildBoar>(AIController->GetPawn()) : nullptr;
	if (!WildBoar)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	FMetropiaDashDelayMemory* DelayMemory = reinterpret_cast<FMetropiaDashDelayMemory*>(NodeMemory);
	DelayMemory->ElapsedTime += DeltaSeconds;

	// 돌진을 시작하기 전에 예고선을 지운다.
	if (DelayMemory->ElapsedTime >= WildBoar->GetRushDelay())
	{
		WildBoar->StopRushWarning();
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}

EBTNodeResult::Type UMetropiaBTTask_DashDelay::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		if (AMetropiaEnemyWildBoar* WildBoar = Cast<AMetropiaEnemyWildBoar>(AIController->GetPawn()))
		{
			WildBoar->StopRushWarning();
		}
	}

	return Super::AbortTask(OwnerComp, NodeMemory);
}

float UMetropiaBTTask_DashDelay::CalculateRushLength(const ACharacter* Enemy) const
{
	const float MaxLength = FMath::Max(0.f, MaxWarningLength);

	const FVector Forward = Enemy->GetActorForwardVector().GetSafeNormal2D();
	const FVector Start = Enemy->GetActorLocation();
	const FVector End = Start + Forward * MaxLength;

	// 실제 캡슐 크기로 쓸어서 DashToWall이 벽을 감지하는 지점과 가깝게 맞춘다.
	const UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(
		Capsule ? Capsule->GetScaledCapsuleRadius() : 40.f,
		Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Enemy);

	// 플레이어 같은 벽이 아닌 대상은 돌진을 멈추지 못하므로 벽 태그가 붙은 첫 충돌만 찾는다.
	TArray<FHitResult> Hits;
	Enemy->GetWorld()->SweepMultiByChannel(
		Hits,
		Start,
		End,
		FQuat::Identity,
		ECC_Visibility,
		Shape,
		Params);

	for (const FHitResult& Hit : Hits)
	{
		const AActor* HitActor = Hit.GetActor();
		if (HitActor && HitActor->ActorHasTag(WallTagName))
		{
			// 벽 앞 WallCheckDistance에서 돌진이 끝나므로 그만큼 짧게 표시한다.
			return FMath::Clamp(Hit.Distance - FMath::Max(0.f, WallCheckDistance), 0.f, MaxLength);
		}
	}

	return MaxLength;
}
