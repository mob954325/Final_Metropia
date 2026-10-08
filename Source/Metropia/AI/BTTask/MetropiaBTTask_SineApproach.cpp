#include "MetropiaBTTask_SineApproach.h"

#include "AIController.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

// 사인 접근 이동 정보 저장용 구조체
struct FMetropiaSineApproachMemory
{
	// 사인파 위상 계산용 누적 시간.
	// 전진/좌우 방향은 매 틱 현재 위치에서 다시 계산하므로 여기 저장하지 않는다.
	float ElapsedTime = 0.f;
	float MoveRequestElapsedTime = 0.f;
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
EBTNodeResult::Type UMetropiaBTTask_SineApproach::ExecuteTask(
	UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		return EBTNodeResult::Failed;
	}

	ACharacter* Character = Cast<ACharacter>(AIController->GetPawn());
	if (!Character)
	{
		return EBTNodeResult::Failed;
	}

	// 실제 이동 속도는 CharacterMovement에서 관리한다.
	Character->GetCharacterMovement()->MaxWalkSpeed = ApproachSpeed;

	FMetropiaSineApproachMemory* Memory =
		reinterpret_cast<FMetropiaSineApproachMemory*>(NodeMemory);

	Memory->ElapsedTime = 0.f;

	// 첫 Tick에서 바로 경로를 계산하도록 초기화한다.
	Memory->MoveRequestElapsedTime = MoveRequestInterval;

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
 * [261007] Navmesh 기준으로 방향을 정한다.
 */
void UMetropiaBTTask_SineApproach::TickTask(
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

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	FMetropiaSineApproachMemory* Memory =
		reinterpret_cast<FMetropiaSineApproachMemory*>(NodeMemory);

	Memory->ElapsedTime += DeltaSeconds;
	Memory->MoveRequestElapsedTime += DeltaSeconds;

	// 플레이어에게 충분히 가까워졌으면 종료
	if (GetDistanceToPlayer(BlackboardComp) <= ReachDistance)
	{
		AIController->StopMovement();

		FinishLatentTask(
			OwnerComp,
			EBTNodeResult::Succeeded
		);

		return;
	}

	// 최대 이동 시간을 초과하면 종료
	if (Memory->ElapsedTime >= MaxApproachTime)
	{
		AIController->StopMovement();

		FinishLatentTask(
			OwnerComp,
			EBTNodeResult::Succeeded
		);

		return;
	}

	// 매 Tick마다 PathFinding 하지 않고 일정 주기로 갱신한다.
	if (Memory->MoveRequestElapsedTime < MoveRequestInterval)
	{
		return;
	}

	Memory->MoveRequestElapsedTime = 0.f;

	const FVector CurrentLocation = Pawn->GetActorLocation();

	const FVector TargetLocation =
		BlackboardComp->GetValueAsVector(
			TargetLocationKey.SelectedKeyName
		);

	UNavigationSystemV1* NavigationSystem =
		FNavigationSystem::GetCurrent<UNavigationSystemV1>(
			Pawn->GetWorld()
		);

	if (!NavigationSystem)
	{
		FinishLatentTask(
			OwnerComp,
			EBTNodeResult::Failed
		);

		return;
	}

	// 현재 위치에서 플레이어까지 NavMesh 경로를 계산한다.
	UNavigationPath* NavigationPath =
		NavigationSystem->FindPathToLocationSynchronously(
			Pawn->GetWorld(),
			CurrentLocation,
			TargetLocation,
			Pawn
		);

	if (!NavigationPath || NavigationPath->PathPoints.Num() < 2)
	{
		return;
	}

	// 현재 경로에서 다음으로 이동해야 할 지점을 가져온다.
	const FVector NextPathPoint = NavigationPath->PathPoints[1];

	FVector PathDirection = NextPathPoint - CurrentLocation;

	PathDirection.Z = 0.f;

	PathDirection = PathDirection.GetSafeNormal();

	if (PathDirection.IsNearlyZero())
	{
		return;
	}

	// NavMesh 경로 진행 방향 기준 오른쪽 벡터를 구한다.
	const FVector RightDirection =
		FVector::CrossProduct(
			FVector::UpVector,
			PathDirection
		).GetSafeNormal();

	const float TwoPi = 2.f * PI;

	// 현재 시간 기준 Sine 좌우 이동량
	const float LateralOffset =
		FMath::Sin(
			Memory->ElapsedTime *
			Frequency *
			TwoPi
		) * Amplitude;

	/*
	 * 다음 PathPoint를 기준으로 좌우 Offset을 준다.
	 *
	 * 즉,
	 * 플레이어 방향 기준이 아니라
	 * NavMesh 경로 진행 방향 기준으로 지그재그한다.
	 */
	FVector DesiredMoveTarget =
		NextPathPoint +
		RightDirection * LateralOffset;

	// Offset으로 인해 NavMesh 밖으로 나갈 수 있으므로 다시 NavMesh 위로 투영한다.
	FNavLocation ProjectedLocation;

	const bool bProjected =
		NavigationSystem->ProjectPointToNavigation(
			DesiredMoveTarget,
			ProjectedLocation,
			FVector(
				NavigationProjectionExtent,
				NavigationProjectionExtent,
				NavigationProjectionExtent
			)
		);

	if (!bProjected)
	{
		// 투영 실패 시 원래 PathPoint를 사용한다.
		DesiredMoveTarget = NextPathPoint;
	}
	else
	{
		DesiredMoveTarget = ProjectedLocation.Location;
	}

	// 실제 이동은 AIController와 PathFollowing에 맡긴다.
	AIController->MoveToLocation(
		DesiredMoveTarget,
		5.f,
		true,   // StopOnOverlap
		true,   // UsePathfinding
		true,   // ProjectDestinationToNavigation
		true,   // CanStrafe
		nullptr,
		true    // AllowPartialPath
	);
}

EBTNodeResult::Type UMetropiaBTTask_SineApproach::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		// Task가 중단되면 현재 MoveTo도 같이 중단한다.
		AIController->StopMovement();
	}

	return EBTNodeResult::Aborted;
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
