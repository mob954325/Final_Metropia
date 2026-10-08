#include "MetropiaEnemyCeilingSpiderAIController.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "Metropia/Enemy/MetropiaEnemyDatas.h"
#include "Perception/AIPerceptionTypes.h"
#include "UObject/ConstructorHelpers.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"

AMetropiaEnemyCeilingSpiderAIController::AMetropiaEnemyCeilingSpiderAIController()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UBehaviorTree> SpiderBehaviorTree(TEXT("/Game/Blueprints/AI/Spider/BP_EnemySpiderBT.BP_EnemySpiderBT"));
	if (SpiderBehaviorTree.Succeeded())
	{
		RunBTAsset = SpiderBehaviorTree.Object;
	}
}

bool AMetropiaEnemyCeilingSpiderAIController::ShouldRunBehaviorTreeOnPossess() const
{
	return false;
}

void AMetropiaEnemyCeilingSpiderAIController::ProcessTargetUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	// 거미는 시야 감지가 아니라 피격과 거미줄 Overlap으로만 활성화됩니다.
}

bool AMetropiaEnemyCeilingSpiderAIController::ActivateSpiderTarget(AMetropiaCharacter* Player)
{
	if (!HasAuthority() || bHasActivated || !IsValid(Player) || !Player->IsPlayerControlled() ||
		(Player->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Player)))
	{
		return false;
	}

	if (!RunBehaviorTreeAsset())
	{
		return false;
	}

	UBlackboardComponent* BlackboardComponent = GetBlackboardComponent();
	APawn* SpiderPawn = GetPawn();
	if (!IsValid(BlackboardComponent) || !IsValid(SpiderPawn))
	{
		return false;
	}

	ChasingPlayer = Player;
	BlackboardComponent->SetValueAsObject(GetPlayerKeyName(), Player);
	BlackboardComponent->SetValueAsVector(TEXT("TargetPosition"), Player->GetActorLocation());
	BlackboardComponent->SetValueAsFloat(TEXT("Distance"), FVector::Dist2D(SpiderPawn->GetActorLocation(), Player->GetActorLocation()));
	bHasActivated = true;
	SetState(EEnemyState::Chase);
	return true;
}

bool AMetropiaEnemyCeilingSpiderAIController::ResumeChaseAfterHit()
{
	if (!HasAuthority() || !bHasActivated || bStoppedForPlayerDeath)
	{
		return false;
	}

	AMetropiaCharacter* Player = ChasingPlayer.Get();
	UBlackboardComponent* BlackboardComponent = GetBlackboardComponent();
	APawn* SpiderPawn = GetPawn();
	if (!IsValid(Player) || !IsValid(BlackboardComponent) || !IsValid(SpiderPawn) ||
		(Player->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Player)))
	{
		return false;
	}

	BlackboardComponent->SetValueAsObject(GetPlayerKeyName(), Player);
	BlackboardComponent->SetValueAsVector(TEXT("TargetPosition"), Player->GetActorLocation());
	BlackboardComponent->SetValueAsFloat(TEXT("Distance"), FVector::Dist2D(SpiderPawn->GetActorLocation(), Player->GetActorLocation()));
	SetState(EEnemyState::Chase);
	return true;
}
void AMetropiaEnemyCeilingSpiderAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || !bHasActivated || bStoppedForPlayerDeath)
	{
		return;
	}

	AMetropiaCharacter* Player = ChasingPlayer.Get();
	UBlackboardComponent* BlackboardComponent = GetBlackboardComponent();
	APawn* SpiderPawn = GetPawn();
	if (!IsValid(Player) || !IsValid(BlackboardComponent) || !IsValid(SpiderPawn) ||
		(Player->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Player)))
	{
		if (IsValid(BlackboardComponent))
		{
			BlackboardComponent->ClearValue(GetPlayerKeyName());
		}
		ChasingPlayer.Reset();
		bStoppedForPlayerDeath = true;
		StopAILogic();
		return;
	}

	BlackboardComponent->SetValueAsVector(TEXT("TargetPosition"), Player->GetActorLocation());
	BlackboardComponent->SetValueAsFloat(TEXT("Distance"), FVector::Dist2D(SpiderPawn->GetActorLocation(), Player->GetActorLocation()));
}