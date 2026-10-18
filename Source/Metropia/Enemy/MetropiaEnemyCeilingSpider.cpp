#include "MetropiaEnemyCeilingSpider.h"

#include "Metropia/AI/MetropiaEnemyCeilingSpiderAIController.h"
#include "Metropia/Actor/Environment/MetropiaSpiderWebTriggerActor.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"
#include "CableComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Metropia/Components/Character/Enemy/MetropiaSpiderDescentComponent.h"

AMetropiaEnemyCeilingSpider::AMetropiaEnemyCeilingSpider()
{
	AIControllerClass = AMetropiaEnemyCeilingSpiderAIController::StaticClass();
	bBlockChase = true; // 피격/거미줄로 활성화되기 전에는 Idle로 대기하며 추격하지 않는다.

	WebCable = CreateDefaultSubobject<UCableComponent>(TEXT("WebCable"));
	WebCable->SetupAttachment(GetRootComponent());
	WebCable->SetAbsolute(true, true, true);
	WebCable->CableWidth = 1.2f;
	WebCable->NumSegments = 24;
	WebCable->SolverIterations = 12;
	WebCable->CableGravityScale = 0.08f;
	WebCable->bEnableStiffness = true;
	WebCable->bEnableCollision = false;
	WebCable->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WebCable->SetCanEverAffectNavigation(false);
	WebCable->SetVisibility(false);
	WebCable->PrimaryComponentTick.bStartWithTickEnabled = false;
	WebCable->ComponentTags.Add(TEXT("IgnoreVisibilityGating"));
	SpiderDescentComponent = CreateDefaultSubobject<UMetropiaSpiderDescentComponent>(TEXT("SpiderDescentComponent"));
	SpiderDescentComponent->OnDescentFinished.AddUObject(this, &ThisClass::CompleteSpiderActivation);
}

void AMetropiaEnemyCeilingSpider::BeginPlay()
{
	Super::BeginPlay();
	// 기존 BP에서도 원형이 아닌 실제 인스턴스의 컴포넌트를 사용한다.
	SpiderDescentComponent = FindComponentByClass<UMetropiaSpiderDescentComponent>();
	WebCable = FindComponentByClass<UCableComponent>();
	if (SpiderDescentComponent)
	{
		SpiderDescentComponent->OnDescentFinished.RemoveAll(this);
		SpiderDescentComponent->OnDescentFinished.AddUObject(this, &ThisClass::CompleteSpiderActivation);
		SpiderDescentComponent->InitializeFadeMaterials();
	}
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
	if (SpiderDescentComponent && SpiderDescentComponent->bUseCeilingDescent &&
		(SpiderDescentComponent->GetPhase() == EMetropiaSpiderDescentPhase::Disabled ||
		 SpiderDescentComponent->GetPhase() == EMetropiaSpiderDescentPhase::Hanging))
	{
		// BT와 추격은 하강 및 착지 대기가 끝난 콜백에서만 활성화한다.
		if (!SpiderDescentComponent->StartDescent(ActivationDelay))
		{
			bIsActivationPending = false;
			PendingActivationPlayer.Reset();
		}
		return;
	}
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

	if (SpiderDescentComponent && SpiderDescentComponent->IsSuspended())
	{
		// 피격 이펙트는 유지하면서 천장/하강 중의 넉백만 제거한다.
		GetCharacterMovement()->ClearAccumulatedForces();
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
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
	if (SpiderDescentComponent)
	{
		SpiderDescentComponent->CancelDescent();
	}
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