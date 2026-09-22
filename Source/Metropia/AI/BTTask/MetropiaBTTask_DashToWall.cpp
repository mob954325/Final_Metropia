#include "MetropiaBTTask_DashToWall.h"

#include "AIController.h"
#include "Metropia/Enemy/MetropiaEnemyWildBoar.h"

UMetropiaBTTask_DashToWall::UMetropiaBTTask_DashToWall()
{
	NodeName = TEXT("Dash to wall");
	
	bNotifyTick = true;
}

EBTNodeResult::Type UMetropiaBTTask_DashToWall::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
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
	
	WildBoar->StartRush();
	
	return EBTNodeResult::InProgress;
}

void UMetropiaBTTask_DashToWall::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		return;
	}
	
	AMetropiaEnemyWildBoar* WildBoar = Cast<AMetropiaEnemyWildBoar>(AIController->GetPawn());
	if (!WildBoar)
	{
		return;
	}
	
	// 벽에 부딪치면 테스크 종료
	FHitResult HitResult;
	if (CheckWall(WildBoar, HitResult))
	{
		WildBoar->StopRush();
		
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}
	
	WildBoar->AddMovementInput(WildBoar->GetActorForwardVector(), 1.0f); // 계속 전진
}

EBTNodeResult::Type UMetropiaBTTask_DashToWall::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		if (AMetropiaEnemyWildBoar* WildBoar = Cast<AMetropiaEnemyWildBoar>(AIController->GetPawn()))
		{
			WildBoar->StopRush();
		}
	}
	
	return Super::AbortTask(OwnerComp, NodeMemory);
}

bool UMetropiaBTTask_DashToWall::CheckWall(ACharacter* Enemy, FHitResult& OutHit) const
{
	// 충돌 확인 캡슐 추가
	const FVector Start = Enemy->GetActorLocation();
	const FVector End = Start + Enemy->GetActorForwardVector() * WallCheckDistance;
	
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(40.f, 90.f);
	
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Enemy); // 본인 충돌 판정 제외
	
	// 충돌 확인
	const bool bHit = Enemy->GetWorld()->SweepSingleByChannel(
		OutHit,
		Start,
		End,
		FQuat::Identity,
		ECC_Visibility,
		Shape,
		Params);
	
	if (!bHit)
	{
		return false;
	}
	
	AActor* HitActor = OutHit.GetActor();
	
	return HitActor && HitActor->ActorHasTag(WallTagName);
}
