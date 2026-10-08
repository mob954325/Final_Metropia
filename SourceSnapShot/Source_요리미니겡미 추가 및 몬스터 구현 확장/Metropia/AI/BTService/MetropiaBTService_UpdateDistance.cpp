#include "MetropiaBTService_UpdateDistance.h"

#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"

UMetropiaBTService_UpdateDistance::UMetropiaBTService_UpdateDistance()
{
	NodeName = TEXT("Check Distance To Player");
}

void UMetropiaBTService_UpdateDistance::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp)
	{
		return;
	}

	const AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(
		BlackboardComp->GetValueAsObject(GetSelectedBlackboardKey())
	);

	if (!Player)
	{
		return;
	}

	const AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		return;
	}

	AMetropiaEnemyCharacterBase* EnemyCharacter =
		Cast<AMetropiaEnemyCharacterBase>(AIController->GetPawn());

	if (!EnemyCharacter)
	{
		return;
	}

	AActor* targetActor = Cast<AActor>(BlackboardComp->GetValueAsObject(GetSelectedBlackboardKey()));
	
	const float Distance = FVector::Dist2D(
		EnemyCharacter->GetActorLocation(),
		targetActor->GetActorLocation()
	);
	
	BlackboardComp->SetValueAsFloat(TargetFloat.SelectedKeyName, Distance);
	BlackboardComp->SetValueAsVector(TargetVector.SelectedKeyName, targetActor->GetActorLocation());
}