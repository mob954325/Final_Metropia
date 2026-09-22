#include "MetropiaBTTask_RotateToTarget.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UMetropiaBTTask_RotateToTarget::UMetropiaBTTask_RotateToTarget()
{
    NodeName = TEXT("Rotate to target");

    bNotifyTick = true;

    OrbitRadius = 500.0f;
    RadiusCorrectionStrength = 1.0f;

    // 1 = 반시계 방향
    // -1 = 시계 방향
    MoveDirection = 1.0f;

    TargetKey.AddObjectFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UMetropiaBTTask_RotateToTarget, TargetKey),
        AActor::StaticClass());
}

EBTNodeResult::Type UMetropiaBTTask_RotateToTarget::ExecuteTask(
    UBehaviorTreeComponent& OwnerComp,
    uint8* NodeMemory)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!AIController)
    {
        return EBTNodeResult::Failed;
    }

    APawn* Pawn = AIController->GetPawn();
    if (!Pawn)
    {
        return EBTNodeResult::Failed;
    }

    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!Blackboard)
    {
        return EBTNodeResult::Failed;
    }

    AActor* TargetActor = Cast<AActor>(
        Blackboard->GetValueAsObject(TargetKey.SelectedKeyName));

    if (!TargetActor)
    {
        return EBTNodeResult::Failed;
    }
    
    return EBTNodeResult::InProgress;
}

void UMetropiaBTTask_RotateToTarget::TickTask(
    UBehaviorTreeComponent& OwnerComp,
    uint8* NodeMemory,
    float DeltaSeconds)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!AIController)
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    APawn* Pawn = AIController->GetPawn();
    if (!Pawn)
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!Blackboard)
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    AActor* TargetActor = Cast<AActor>(
        Blackboard->GetValueAsObject(TargetKey.SelectedKeyName));

    if (!TargetActor)
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    const FVector PawnLocation = Pawn->GetActorLocation();
    const FVector TargetLocation = TargetActor->GetActorLocation();

    // Target -> Enemy 방향
    FVector RadialDirection = PawnLocation - TargetLocation;
    RadialDirection.Z = 0.0f;

    const float CurrentDistance = RadialDirection.Size();

    if (CurrentDistance <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    RadialDirection.Normalize();

    // 원의 접선 방향
    FVector TangentDirection = FVector::CrossProduct(
        FVector::UpVector,
        RadialDirection);

    TangentDirection *= MoveDirection;

    // -------------------------------------------------
    // 목표 반경에서 벗어나면 안쪽/바깥쪽으로 보정
    // -------------------------------------------------

    const float DistanceError = CurrentDistance - OrbitRadius;

    FVector CorrectionDirection =
        -RadialDirection
        * (DistanceError / OrbitRadius)
        * RadiusCorrectionStrength;

    // 접선 이동 + 반경 보정
    FVector MoveVector = TangentDirection + CorrectionDirection;
    MoveVector.Z = 0.0f;
    MoveVector.Normalize();

    Pawn->AddMovementInput(MoveVector, 1.0f);

    // Target을 바라보면서 이동하고 싶다면
    FVector LookDirection = TargetLocation - PawnLocation;
    LookDirection.Z = 0.0f;

    if (!LookDirection.IsNearlyZero())
    {
        const FRotator TargetRotation = LookDirection.Rotation();

        Pawn->SetActorRotation(
            FMath::RInterpTo(
                Pawn->GetActorRotation(),
                TargetRotation,
                DeltaSeconds,
                5.0f));
    }

    FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
}