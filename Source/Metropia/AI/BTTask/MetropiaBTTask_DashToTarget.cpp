#include "MetropiaBTTask_DashToTarget.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

class UCharacterMovementComponent;

// 대쉬 정보 저장용 구조체
struct FMetropiaDashToTargetMemory
{
	FVector StartLocation = FVector::ZeroVector;
	FVector DashEndLocation = FVector::ZeroVector;
	FVector DashDirection = FVector::ZeroVector;
	FVector LastLocation = FVector::ZeroVector;

	float ElapsedTime = 0.f;
	float StuckTime = 0.f;
	float DashSpeed = 0.f;
};

UMetropiaBTTask_DashToTarget::UMetropiaBTTask_DashToTarget()
{
	NodeName = TEXT("Dash to targetLocation");
	
	bNotifyTick = true;
}

/**
 * @brief 대쉬 시작 정보를 초기화합니다.
 * @author 이성호
 * @return 대쉬 가능하면 InProgress, 
 *			목표 위치가 너무 가까우면 Succeeded, 
 *			유효하지 않은 상태면 Failed를 반환합니다.
 */
EBTNodeResult::Type UMetropiaBTTask_DashToTarget::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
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

	if (MaxDashTime <= KINDA_SMALL_NUMBER || DashDistance <= KINDA_SMALL_NUMBER)
	{
		return EBTNodeResult::Failed;
	}

	const FVector StartLocation = Pawn->GetActorLocation();
	const FVector TargetLocation = BlackboardComp->GetValueAsVector(TargetLocationKey.SelectedKeyName);

	FVector ToTarget = TargetLocation - StartLocation;

	// 지상 대쉬 기준. Z축 이동 방지.
	ToTarget.Z = 0.f;

	const float DistanceToTarget = ToTarget.Size();
	if (DistanceToTarget <= KINDA_SMALL_NUMBER)
	{
		return EBTNodeResult::Succeeded;
	}

	FVector DashDirection = ToTarget.GetSafeNormal();

	// 목표 위치까지만 대쉬하고 싶으면 Min 유지.
	// 목표 위치를 지나쳐서 DashDistance만큼 돌진하고 싶으면 FMath::Min 제거.
	const float ActualDashDistance = FMath::Min(DashDistance, DistanceToTarget);

	FMetropiaDashToTargetMemory* DashMemory = reinterpret_cast<FMetropiaDashToTargetMemory*>(NodeMemory); // 엔진이 제공하는 빈 메모리 공간 사용
	
	// 초기화
	DashMemory->StartLocation = StartLocation;
	DashMemory->DashDirection = DashDirection;
	DashMemory->DashEndLocation = StartLocation + DashDirection * ActualDashDistance;
	DashMemory->LastLocation = StartLocation;
	DashMemory->ElapsedTime = 0.f;
	DashMemory->StuckTime = 0.f;
	DashMemory->DashSpeed = DashSpeed;

	AIController->StopMovement();

	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
		{
			MovementComp->StopMovementImmediately();
		}
	}

	FRotator LookRotation = DashDirection.Rotation();
	LookRotation.Pitch = 0.f;
	LookRotation.Roll = 0.f;
	Pawn->SetActorRotation(LookRotation);

	return EBTNodeResult::InProgress;
}

/**
 * @brief 돌진에 대한 내용을 갱신합니다.
 * @author 이성호
 * @details NodeMemory에 저장된 대쉬 방향과 속도를 사용해 Pawn을 이동시키고,
 *          도달 거리, 충돌, 스턱, 최대 대쉬 시간을 검사해 Task를 종료합니다.
 * 처리 순서:
 * 1. 대쉬 누적 시간 증가
 * 2. 목표 지점 도달 여부 확인
 * 3. 대쉬 방향으로 이동
 * 4. 실제 이동 거리 기반으로 스턱 시간 갱신
 * 5. BlockingHit 발생 시 대쉬 종료
 * 6. 스턱 시간이 한계를 넘으면 실패 처리
 * 7. 시작 위치로부터 도착 위치까지 전체 거리를 이동했거나, 최대 대쉬 시간이 지나면 성공 처리
 */
void UMetropiaBTTask_DashToTarget::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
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

	FMetropiaDashToTargetMemory* DashMemory = reinterpret_cast<FMetropiaDashToTargetMemory*>(NodeMemory);

	// 1.
	DashMemory->ElapsedTime += DeltaSeconds;

	const FVector CurrentLocation = Pawn->GetActorLocation();
	const float DistanceToEnd = FVector::Dist(CurrentLocation, DashMemory->DashEndLocation);

	// 2. 
	if (DistanceToEnd <= ReachDistance)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	const float MoveDistance = DashMemory->DashSpeed * DeltaSeconds;
	const float ClampedMoveDistance = FMath::Min(MoveDistance, DistanceToEnd);

	const FVector DeltaMove = DashMemory->DashDirection * ClampedMoveDistance;

	// 3.
	FHitResult HitResult;
	Pawn->AddActorWorldOffset( // 현재 위치에서 입력한 벡터 값만큼 이동
		DeltaMove,
		true,
		&HitResult,
		ETeleportType::None
	);

	const FVector NewLocation = Pawn->GetActorLocation();
	const float ActualMovedDistance = FVector::Dist(NewLocation, DashMemory->LastLocation);

	// 4.
	// 이번 틱에 기대한 이동량(ClampedMoveDistance) 대비 실제 이동량이 부족하면 막힘으로 간주.
	// 고정 거리 임계값을 쓰면 "느리지만 정상 이동"도 막힘으로 오판되고 프레임레이트에 의존하므로,
	// 기대 이동량 대비 비율(StuckMoveRatio)로 판정해 속도/프레임레이트에 무관하게 만든다.
	if (ActualMovedDistance < ClampedMoveDistance * StuckMoveRatio)
	{
		DashMemory->StuckTime += DeltaSeconds;
	}
	else
	{
		DashMemory->StuckTime = 0.f;
	}

	DashMemory->LastLocation = NewLocation;

	// 5.
	// 벽, 기둥, 다른 Pawn 등에 막히면 대쉬 종료.
	// 여기서는 공격 패턴을 "시도했다"고 보고 Success 처리.
	if (HitResult.bBlockingHit)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	if (DashMemory->StuckTime >= StuckTimeLimit) // 6.
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	// 7. 시작 위치로부터 도착 위치까지의 전체 거리를 이동했는지 검사.
	// 시작 지점에서 실제 이동한 거리가 목표까지의 전체 대쉬 거리 이상이면 도착으로 간주.
	// 외부 힘으로 순 진행이 막혀 다른 종료 조건이 모두 회피되는 경우를 대비해,
	// MaxDashTime을 시간 상한 안전장치로 함께 검사한다(무조건 종료 보장).
	const float TravelledDistance = FVector::Dist(DashMemory->StartLocation, NewLocation);
	const float TotalDashDistance = FVector::Dist(DashMemory->StartLocation, DashMemory->DashEndLocation);
	if (TravelledDistance >= TotalDashDistance || DashMemory->ElapsedTime >= MaxDashTime)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}
}

uint16 UMetropiaBTTask_DashToTarget::GetInstanceMemorySize() const
{
	return sizeof(FMetropiaDashToTargetMemory);
}
