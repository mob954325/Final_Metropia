#include "MetropiaBTService_EnemySetSpeed.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"

UMetropiaBTService_EnemySetSpeed::UMetropiaBTService_EnemySetSpeed()
{
	NodeName = TEXT("Set Enemy Max Speed");
	
	bNotifyBecomeRelevant = true;
	bNotifyTick = false;
}

void UMetropiaBTService_EnemySetSpeed::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
	
	AAIController* controller = OwnerComp.GetAIOwner();
	if (controller == nullptr)
	{
		return;
	}	
	
	AMetropiaEnemyCharacterBase* character = Cast<AMetropiaEnemyCharacterBase>(controller->GetCharacter());
	if (character == nullptr)
	{
		return;
	}
	
	UBlackboardComponent* blackboard = OwnerComp.GetBlackboardComponent();
	if (blackboard == nullptr)
	{
		return;
	}
	
	blackboard->SetValueAsFloat(targetActorKey.SelectedKeyName, speed);
	character->SetMaxSpeed(speed);
}