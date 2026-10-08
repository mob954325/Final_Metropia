#include "MetropiaBTService_SetMoveDelay.h"

#include "Metropia/AI/MetropiaRivalEnemyAIController.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyMapMoverComponent.h"
#include "Metropia/Enemy/MetropiaRivalPlayerEnemy.h"

UMetropiaBTService_SetMoveDelay::UMetropiaBTService_SetMoveDelay()
{
	NodeName = TEXT("Set Move Delay On State Enter");

	bNotifyBecomeRelevant = true;
	bNotifyTick = false;
}

void UMetropiaBTService_SetMoveDelay::OnBecomeRelevant(
	UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory
)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);

	AAIController* AIController = OwnerComp.GetAIOwner();

	if (AIController == nullptr)
	{
		return;
	}

	AMetropiaRivalPlayerEnemy* Enemy =
		Cast<AMetropiaRivalPlayerEnemy>(AIController->GetPawn());

	if (Enemy == nullptr)
	{
		return;
	}

	UMetropiaEnemyMapMoverComponent* MoverComp =
		Enemy->GetComponentByClass<UMetropiaEnemyMapMoverComponent>();

	if (MoverComp == nullptr)
	{
		return;
	}

	MoverComp->SetMinNodeMoveTime(minMoveDelay);
	MoverComp->SetMaxNodeMoveTime(maxMoveDelay);
}
