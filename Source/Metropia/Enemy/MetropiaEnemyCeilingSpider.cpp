#include "MetropiaEnemyCeilingSpider.h"

#include "Metropia/AI/MetropiaEnemyCeilingSpiderAIController.h"
#include "Metropia/Actor/Environment/MetropiaSpiderWebTriggerActor.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

AMetropiaEnemyCeilingSpider::AMetropiaEnemyCeilingSpider()
{
	AIControllerClass = AMetropiaEnemyCeilingSpiderAIController::StaticClass();
	bBlockChase = true; // 피격/거미줄로 활성화되기 전에는 Idle로 대기하며 추격하지 않는다.
}

void AMetropiaEnemyCeilingSpider::ActivateSpider(AMetropiaCharacter* Player)
{
	if (!HasAuthority() || bIsActivated || bIsActivationPending || !IsValid(Player) ||
		!Player->IsPlayerControlled() || IMetropiaCombatInterface::Execute_IsDead(this) ||
		(Player->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Player)))
	{
		return;
	}

	bIsActivationPending = true;
	PendingActivationPlayer = Player;
	CompleteSpiderActivation();
}

void AMetropiaEnemyCeilingSpider::CompleteSpiderActivation()
{
	if (!HasAuthority() || !bIsActivationPending)
	{
		return;
	}

	AMetropiaCharacter* Player = PendingActivationPlayer.Get();
	bIsActivationPending = false;
	PendingActivationPlayer.Reset();
	if (!IsValid(Player) || IMetropiaCombatInterface::Execute_IsDead(this) ||
		(Player->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Player)))
	{
		return;
	}

	AMetropiaEnemyCeilingSpiderAIController* SpiderController =
		Cast<AMetropiaEnemyCeilingSpiderAIController>(GetController());
	// 활성화 중 SetState(Chase)가 차단되지 않도록 먼저 풀고, 활성화에 실패하면 원래 값으로 되돌린다.
	const bool bWasChaseBlocked = IsChaseBlocked();
	SetChaseBlocked(false);
	if (IsValid(SpiderController) && SpiderController->ActivateSpiderTarget(Player))
	{
		bIsActivated = true;
	}
	else
	{
		SetChaseBlocked(bWasChaseBlocked);
	}
}
void AMetropiaEnemyCeilingSpider::OnHit_Implementation(AActor* SourceActor, AActor* TargetActor)
{
	Super::OnHit_Implementation(SourceActor, TargetActor);
	if (!HasAuthority())
	{
		return;
	}

	if (bIsActivated)
	{
		if (AMetropiaEnemyCeilingSpiderAIController* SpiderController =
			Cast<AMetropiaEnemyCeilingSpiderAIController>(GetController()))
		{
			SpiderController->ResumeChaseAfterHit();
		}
		return;
	}

	ActivateSpider(ResolvePlayerAttacker(SourceActor));
}

void AMetropiaEnemyCeilingSpider::Die_Implementation(AActor* SourceActor)
{
	bIsActivationPending = false;
	PendingActivationPlayer.Reset();
	Super::Die_Implementation(SourceActor);
}
void AMetropiaEnemyCeilingSpider::OnSpiderWebTriggered(AMetropiaCharacter* Player)
{
	ActivateSpider(Player);
}

AMetropiaCharacter* AMetropiaEnemyCeilingSpider::ResolvePlayerAttacker(AActor* SourceActor) const
{
	if (!IsValid(SourceActor))
	{
		return nullptr;
	}

	if (AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(SourceActor))
	{
		return Player->IsPlayerControlled() ? Player : nullptr;
	}

	if (AMetropiaCharacter* InstigatorCharacter = Cast<AMetropiaCharacter>(SourceActor->GetInstigator()))
	{
		return InstigatorCharacter->IsPlayerControlled() ? InstigatorCharacter : nullptr;
	}

	if (AMetropiaCharacter* OwnerCharacter = Cast<AMetropiaCharacter>(SourceActor->GetOwner()))
	{
		return OwnerCharacter->IsPlayerControlled() ? OwnerCharacter : nullptr;
	}

	AController* InstigatorController = SourceActor->GetInstigatorController();
	AMetropiaCharacter* ControllerPlayer = InstigatorController
		? Cast<AMetropiaCharacter>(InstigatorController->GetPawn()) : nullptr;
	return IsValid(ControllerPlayer) && ControllerPlayer->IsPlayerControlled() ? ControllerPlayer : nullptr;
}