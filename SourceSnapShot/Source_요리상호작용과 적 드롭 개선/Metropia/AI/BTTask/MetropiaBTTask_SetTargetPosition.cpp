#include "MetropiaBTTask_SetTargetPosition.h"

#include "BehaviorTree/BlackboardComponent.h"

UMetropiaBTTask_SetTargetPosition::UMetropiaBTTask_SetTargetPosition()
{
	NodeName = TEXT("Set Target Position");

	// ActorKey는 AActor 타입 Object Key만 선택 가능
	ActorKey.AddObjectFilter(
		this,
		GET_MEMBER_NAME_CHECKED(UMetropiaBTTask_SetTargetPosition, ActorKey),
		AActor::StaticClass()
	);

	// BlackboardKey는 위치를 저장할 Vector Key만 선택 가능
	BlackboardKey.AddVectorFilter(
		this,
		GET_MEMBER_NAME_CHECKED(UMetropiaBTTask_SetTargetPosition, BlackboardKey)
	);
}

EBTNodeResult::Type UMetropiaBTTask_SetTargetPosition::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* BlackboardComponent = OwnerComp.GetBlackboardComponent();
	if (BlackboardComponent == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	UObject* ActorObject = BlackboardComponent->GetValueAsObject(ActorKey.SelectedKeyName);
	AActor* TargetActor = Cast<AActor>(ActorObject);

	if (TargetActor == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	const FVector TargetLocation = TargetActor->GetActorLocation();

	BlackboardComponent->SetValueAsVector(
		BlackboardKey.SelectedKeyName,
		TargetLocation
	);

	return EBTNodeResult::Succeeded;
}

void UMetropiaBTTask_SetTargetPosition::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);

	const UBlackboardData* BlackboardAsset = GetBlackboardAsset();
	if (BlackboardAsset == nullptr)
	{
		return;
	}

	ActorKey.ResolveSelectedKey(*BlackboardAsset);
}
