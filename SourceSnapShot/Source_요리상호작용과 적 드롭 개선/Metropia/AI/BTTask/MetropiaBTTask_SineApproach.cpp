#include "MetropiaBTTask_SineApproach.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

// 사인 접근 이동 정보 저장용 구조체
struct FMetropiaSineApproachMemory
{
	// 사인파 위상 계산용 누적 시간.
	// 전진/좌우 방향은 매 틱 현재 위치에서 다시 계산하므로 여기 저장하지 않는다.
	float ElapsedTime = 0.f;
};

UMetropiaBTTask_SineApproach::UMetropiaBTTask_SineApproach()
{
	NodeName = TEXT("Sine Approach To TargetLocation");

	bNotifyTick = true;
}

/**
 * @brief 사인 접근을 시작합니다.
 * @details 유효성 검사 후 사인파 누적 시간을 0으로 초기화합니다.
 *			전진/좌우 방향은 매 틱 현재 위치에서 목표를 향해 다시 계산하므로 여기서는 저장하지 않습니다.
 * @return 접근 가능하면 InProgress, 이미 도달 거리 안이면 Succeeded, 유효하지 않은 상태면 Failed를 반환합니다.
 */
EBTNodeResult::Type UMetropiaBTTask_SineApproach::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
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

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp)
	{
		return EBTNodeResult::Failed;
	}

	if (TargetLocationKey.SelectedKeyName.IsNone())
	{
		return EBTNodeResult::Failed;
	}

	if (ApproachSpeed <= KINDA_SMALL_NUMBER || MaxApproachTime <= KINDA_SMALL_NUMBER)
	{
		return EBTNodeResult::Failed;
	}

	if (GetDistanceToPlayer(BlackboardComp) <= ReachDistance)
	{
		return EBTNodeResult::Succeeded;
	}

	FMetropiaSineApproachMemory* Memory = reinterpret_cast<FMetropiaSineApproachMemory*>(NodeMemory);
	Memory->ElapsedTime = 0.f;

	AIController->StopMovement();

	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
		{
			MovementComp->StopMovementImmediately();
		}
	}

	return EBTNodeResult::InProgress;
}

/**
 * @brief 사인 접근 이동을 매 틱 갱신합니다.
 * @details 전진 방향으로 ApproachSpeed만큼, 좌우 방향으로 사인파 오프셋의 프레임 간 증분만큼 이동시킵니다.
 * 처리 순서:
 * 1. 누적 시간 증가
 * 2. 목표 지점 도달 여부 확인 -> blackboard의 Distance 값으로 확인
 * 3. 현재 위치에서 목표를 향해 전진/좌우 방향을 매 틱 다시 계산 (호밍)
 * 4. 전진 이동량과 사인파 좌우 증분 이동량을 합성
 * 5. 스윕 이동 실행, BlockingHit 발생 시 접근 종료(Succeeded)
 * 6. 최대 접근 시간이 지나면 안전장치로 Succeeded 처리
 */
void UMetropiaBTTask_SineApproach::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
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

	FMetropiaSineApproachMemory* Memory = reinterpret_cast<FMetropiaSineApproachMemory*>(NodeMemory);

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	// 1.
	const float PreviousElapsedTime = Memory->ElapsedTime;
	Memory->ElapsedTime += DeltaSeconds;

	// 2.
	if (GetDistanceToPlayer(BlackboardComp) <= ReachDistance)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	// 3. 매 틱 현재 위치에서 목표를 향해 방향을 다시 계산한다(호밍).
	//    ExecuteTask 시점 방향에 고정하면 목표를 지나쳐 오버슛/역주행이 발생하므로 반드시 갱신한다.
	const FVector CurrentLocation = Pawn->GetActorLocation();
	const FVector TargetLocation = BlackboardComp->GetValueAsVector(TargetLocationKey.SelectedKeyName);

	FVector ToTarget = TargetLocation - CurrentLocation;
	ToTarget.Z = 0.f; // 수평면에서만 지그재그로 접근한다.

	const FVector ForwardDirection = ToTarget.GetSafeNormal();
	const FVector RightDirection = FVector::CrossProduct(FVector::UpVector, ForwardDirection).GetSafeNormal();

	// 4.
	const float ForwardMoveDistance = ApproachSpeed * DeltaSeconds;

	const float TwoPi = 2.f * PI;
	const float PreviousLateralOffset = FMath::Sin(PreviousElapsedTime * Frequency * TwoPi) * Amplitude;
	const float CurrentLateralOffset = FMath::Sin(Memory->ElapsedTime * Frequency * TwoPi) * Amplitude;
	const float LateralDelta = CurrentLateralOffset - PreviousLateralOffset;

	const FVector DeltaMove = ForwardDirection * ForwardMoveDistance + RightDirection * LateralDelta;

	// 5.
	FHitResult HitResult;
	Pawn->AddActorWorldOffset(
		DeltaMove,
		true,
		&HitResult,
		ETeleportType::None
	);
	
	if (HitResult.bBlockingHit)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	// 6.
	if (Memory->ElapsedTime >= MaxApproachTime)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}
}

uint16 UMetropiaBTTask_SineApproach::GetInstanceMemorySize() const
{
	return sizeof(FMetropiaSineApproachMemory);
}

float UMetropiaBTTask_SineApproach::GetDistanceToPlayer(UBlackboardComponent* blackBoard) const
{
	if (DistanceKey.IsNone())
	{	
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBTTask_SineApproach::GetDistanceToPlayer : No distance key selected"));
		return -1;
	}
	
	return blackBoard->GetValueAsFloat(DistanceKey.SelectedKeyName);
}
