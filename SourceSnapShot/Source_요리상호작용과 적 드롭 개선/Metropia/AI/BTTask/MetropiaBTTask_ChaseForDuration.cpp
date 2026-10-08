#include "MetropiaBTTask_ChaseForDuration.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Navigation/PathFollowingComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/CapsuleComponent.h"

struct FMetropiaChaseForDurationMemory
{
	float ElapsedTime = 0.f;
};

UMetropiaBTTask_ChaseForDuration::UMetropiaBTTask_ChaseForDuration()
{
	NodeName = TEXT("Chase for duration");
	bNotifyTick = true;

	TargetKey.AddObjectFilter(
		this,
		GET_MEMBER_NAME_CHECKED(UMetropiaBTTask_ChaseForDuration, TargetKey),
		AActor::StaticClass());
}

EBTNodeResult::Type UMetropiaBTTask_ChaseForDuration::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!IsValid(AIController) || !IsValid(AIController->GetPawn()))
	{
		return EBTNodeResult::Failed;
	}

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!IsValid(BlackboardComp) ||
		TargetKey.SelectedKeyName.IsNone() ||
		Duration <= KINDA_SMALL_NUMBER)
	{
		return EBTNodeResult::Failed;
	}

	AActor* TargetActor = Cast<AActor>(BlackboardComp->GetValueAsObject(TargetKey.SelectedKeyName));
	if (!IsValid(TargetActor))
	{
		return EBTNodeResult::Failed;
	}

	FMetropiaChaseForDurationMemory* Memory = reinterpret_cast<FMetropiaChaseForDurationMemory*>(NodeMemory);
	Memory->ElapsedTime = 0.f;

	if (AIController->MoveToActor(TargetActor) == EPathFollowingRequestResult::Failed)
	{
		return EBTNodeResult::Failed;
	}

	return EBTNodeResult::InProgress;
}

void UMetropiaBTTask_ChaseForDuration::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
                                                float DeltaSeconds)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!IsValid(AIController) || !IsValid(AIController->GetPawn()))
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	FMetropiaChaseForDurationMemory* Memory = reinterpret_cast<FMetropiaChaseForDurationMemory*>(NodeMemory);
	Memory->ElapsedTime += DeltaSeconds;

	UE_LOG(LogTemp, Warning, TEXT("[ChaseForDuration task] Elapsed Time : %f"), Memory->ElapsedTime);
	
	if (Memory->ElapsedTime >= Duration)
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!IsValid(BlackboardComp))
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	AActor* TargetActor = Cast<AActor>(BlackboardComp->GetValueAsObject(TargetKey.SelectedKeyName));
	if (!IsValid(TargetActor))
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	UPathFollowingComponent* PathFollowingComp = AIController->GetPathFollowingComponent();
	const bool bNeedsMoveRequest =
		!IsValid(PathFollowingComp) ||
		PathFollowingComp->GetMoveGoal() != TargetActor ||
		AIController->GetMoveStatus() != EPathFollowingStatus::Moving;	
	
	if (bNeedsMoveRequest &&
		AIController->MoveToActor(TargetActor) == EPathFollowingRequestResult::Failed)
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
	}
}

EBTNodeResult::Type UMetropiaBTTask_ChaseForDuration::AbortTask(
	UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}

	return Super::AbortTask(OwnerComp, NodeMemory);
}

uint16 UMetropiaBTTask_ChaseForDuration::GetInstanceMemorySize() const
{
	return sizeof(FMetropiaChaseForDurationMemory);
}
