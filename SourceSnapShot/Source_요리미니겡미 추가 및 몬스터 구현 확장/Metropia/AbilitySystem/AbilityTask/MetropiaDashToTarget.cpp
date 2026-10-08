#include "MetropiaDashToTarget.h"

#include "AIController.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UMetropiaDashToTarget::UMetropiaDashToTarget()
{
	bTickingTask = true;
}

UMetropiaDashToTarget* UMetropiaDashToTarget::CreateDashToTarget(
	UGameplayAbility* OwningAbility,
	APawn* InPawn,
	const FVector& InTargetLocation,
	float InDashSpeed,
	float InDashDistance,
	float InMaxDashTime,
	float InReachDistance,
	float InStuckTimeLimit,
	float InStuckMoveRatio)
{
	UMetropiaDashToTarget* Task = NewAbilityTask<UMetropiaDashToTarget>(OwningAbility);
	if (!Task)
	{
		return nullptr;
	}

	Task->DashPawn = InPawn;
	Task->TargetLocation = InTargetLocation;
	Task->DashSpeed = InDashSpeed;
	Task->DashDistance = InDashDistance;
	Task->MaxDashTime = InMaxDashTime;
	Task->ReachDistance = InReachDistance;
	Task->StuckTimeLimit = InStuckTimeLimit;
	Task->StuckMoveRatio = InStuckMoveRatio;
	return Task;
}

void UMetropiaDashToTarget::Activate()
{
	Super::Activate();

	if (!IsValid(DashPawn) ||
		MaxDashTime <= KINDA_SMALL_NUMBER ||
		DashDistance <= KINDA_SMALL_NUMBER)
	{
		FinishTask(false);
		return;
	}

	StartLocation = DashPawn->GetActorLocation();
	FVector ToTarget = TargetLocation - StartLocation;
	ToTarget.Z = 0.f;

	const float DistanceToTarget = ToTarget.Size();
	if (DistanceToTarget <= KINDA_SMALL_NUMBER)
	{
		FinishTask(true);
		return;
	}

	DashDirection = ToTarget.GetSafeNormal();
	const float ActualDashDistance = FMath::Min(DashDistance, DistanceToTarget);
	DashEndLocation = StartLocation + DashDirection * ActualDashDistance;
	LastLocation = StartLocation;
	ElapsedTime = 0.f;
	StuckTime = 0.f;

	if (AAIController* AIController = Cast<AAIController>(DashPawn->GetController()))
	{
		AIController->StopMovement();
	}

	if (ACharacter* Character = Cast<ACharacter>(DashPawn))
	{
		if (UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement())
		{
			MovementComponent->StopMovementImmediately();
		}
	}

	FRotator LookRotation = DashDirection.Rotation();
	LookRotation.Pitch = 0.f;
	LookRotation.Roll = 0.f;
	DashPawn->SetActorRotation(LookRotation);
}

void UMetropiaDashToTarget::TickTask(float DeltaTime)
{
	Super::TickTask(DeltaTime);

	if (bFinished)
	{
		return;
	}

	if (!IsValid(DashPawn))
	{
		FinishTask(false);
		return;
	}

	ElapsedTime += DeltaTime;

	const FVector CurrentLocation = DashPawn->GetActorLocation();
	const float DistanceToEnd = FVector::Dist(CurrentLocation, DashEndLocation);
	if (DistanceToEnd <= ReachDistance)
	{
		FinishTask(true);
		return;
	}

	const float MoveDistance = DashSpeed * DeltaTime;
	const float ClampedMoveDistance = FMath::Min(MoveDistance, DistanceToEnd);
	const FVector DeltaMove = DashDirection * ClampedMoveDistance;

	FHitResult HitResult;
	DashPawn->AddActorWorldOffset(
		DeltaMove,
		true,
		&HitResult,
		ETeleportType::None);

	const FVector NewLocation = DashPawn->GetActorLocation();
	const float ActualMovedDistance = FVector::Dist(NewLocation, LastLocation);
	if (ActualMovedDistance < ClampedMoveDistance * StuckMoveRatio)
	{
		StuckTime += DeltaTime;
	}
	else
	{
		StuckTime = 0.f;
	}

	LastLocation = NewLocation;

	if (HitResult.bBlockingHit)
	{
		FinishTask(true);
		return;
	}

	if (StuckTime >= StuckTimeLimit)
	{
		FinishTask(false);
		return;
	}

	const float TravelledDistance = FVector::Dist(StartLocation, NewLocation);
	const float TotalDashDistance = FVector::Dist(StartLocation, DashEndLocation);
	if (TravelledDistance >= TotalDashDistance || ElapsedTime >= MaxDashTime)
	{
		FinishTask(true);
	}
}

void UMetropiaDashToTarget::FinishTask(bool bSucceeded)
{
	if (bFinished)
	{
		return;
	}

	bFinished = true;
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		if (bSucceeded)
		{
			OnCompleted.Broadcast();
		}
		else
		{
			OnFailed.Broadcast();
		}
	}

	EndTask();
}
