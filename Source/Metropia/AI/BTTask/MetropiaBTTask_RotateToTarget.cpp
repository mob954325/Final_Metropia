#include "MetropiaBTTask_RotateToTarget.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace
{
	// ------------------------------------------------------------------
	// 궤도 이동의 NavMesh 보호. 궤도 이동은 AddMovementInput으로 직접 밀기 때문에 경로 탐색이 아니라
	// NavMesh를 전혀 보지 않는다. 그래서 가장자리 밖으로 나가거나 이미 나간 박쥐를 되돌린다.
	// 튜닝이 필요하면 UPROPERTY로 올린다.
	// ------------------------------------------------------------------

	// 이동 중인 적이 NavMesh 위인지 볼 때 쓰는 질의 범위. 경로 탐색의 기본 질의 범위와 같게 둔다.
	const FVector PawnNavExtent(50.f, 50.f, 250.f);
	// 앞으로 갈 지점은 가장자리를 정확히 보려고 수평 허용 오차를 작게 둔다.
	const FVector CandidateNavExtent(15.f, 15.f, 250.f);
	// 이탈했을 때 가까운 NavMesh를 찾는 범위.
	const FVector RecoverNavExtent(400.f, 400.f, 300.f);
	// 다른 층의 NavMesh에 투영되는 것을 막는다.
	constexpr float NavMaxHeightDiff = 150.f;
	// 이 거리만큼 앞이 NavMesh 밖이면 그 방향으로는 가지 않는다.
	constexpr float NavLookahead = 60.f;
	// 걸어서 복귀하지 못하고 이 시간이 지나면 가까운 NavMesh 지점으로 옮긴다.
	constexpr float MaxOffNavSeconds = 1.5f;
	// 두 캡슐 반경의 합에 더하는 여유. 궤도 반경이 이보다 작으면 올려서 쓴다.
	constexpr float OrbitRadiusMargin = 20.f;

	// 적마다 필요한 값. 태스크 노드는 인스턴스가 공유되므로 폰별로 따로 들고 있는다.
	struct FOrbitNavState
	{
		double OffNavSince = -1.0;
		double LastTickTime = -1.0;
		float DirectionSign = 1.f;
	};

	TMap<TWeakObjectPtr<const APawn>, FOrbitNavState> GOrbitNavStates;

	FOrbitNavState& FindOrbitNavState(const APawn* Pawn)
	{
		if (GOrbitNavStates.Num() > 32)
		{
			for (auto It = GOrbitNavStates.CreateIterator(); It; ++It)
			{
				if (!It.Key().IsValid())
				{
					It.RemoveCurrent();
				}
			}
		}
		return GOrbitNavStates.FindOrAdd(Pawn);
	}

	// 궤도 반경이 두 캡슐보다 작으면 서로 파고든 채로 도는 꼴이 된다.
	float ClampOrbitRadius(float ConfiguredRadius, float PawnRadius, float TargetRadius)
	{
		return FMath::Max(ConfiguredRadius, PawnRadius + TargetRadius + OrbitRadiusMargin);
	}

	// 목표 주위를 도는 수평 이동 방향(정규화)을 구한다. 목표와 거의 겹쳐 방향을 정할 수 없으면 false.
	bool ComputeOrbitMoveVector(
		const FVector& PawnLocation,
		const FVector& TargetLocation,
		float OrbitRadius,
		float RadiusCorrectionStrength,
		float DirectionSign,
		FVector& OutMoveVector)
	{
		// Target -> Enemy 방향
		FVector RadialDirection = PawnLocation - TargetLocation;
		RadialDirection.Z = 0.f;

		const float CurrentDistance = RadialDirection.Size();
		if (CurrentDistance <= KINDA_SMALL_NUMBER || OrbitRadius <= KINDA_SMALL_NUMBER)
		{
			return false;
		}

		RadialDirection /= CurrentDistance;

		// 원의 접선 방향. 1 = 반시계, -1 = 시계 방향
		const FVector TangentDirection = FVector::CrossProduct(FVector::UpVector, RadialDirection) * DirectionSign;

		// 목표 반경에서 벗어나면 안쪽/바깥쪽으로 보정한다.
		const float DistanceError = CurrentDistance - OrbitRadius;
		const FVector CorrectionDirection =
			-RadialDirection * (DistanceError / OrbitRadius) * RadiusCorrectionStrength;

		// 접선 이동 + 반경 보정
		FVector MoveVector = TangentDirection + CorrectionDirection;
		MoveVector.Z = 0.f;
		if (!MoveVector.Normalize())
		{
			return false;
		}

		OutMoveVector = MoveVector;
		return true;
	}

	bool ProjectOnNav(
		UNavigationSystemV1& Navigation,
		const APawn& Pawn,
		const FVector& Point,
		const FVector& Extent,
		FNavLocation& OutLocation)
	{
		return Navigation.ProjectPointToNavigation(Point, OutLocation, Extent, &Pawn.GetNavAgentPropertiesRef())
			&& FMath::Abs(OutLocation.Location.Z - Point.Z) <= NavMaxHeightDiff;
	}

	/**
	 * 이번 틱의 궤도 이동 방향을 NavMesh 안에 머물도록 조정한다.
	 * - NavMesh 위: 앞 지점이 NavMesh 밖이면 반대 방향 → 목표 쪽 직진 순서로 갈 수 있는 방향을 고른다.
	 * - NavMesh 밖: 가장 가까운 NavMesh 지점 쪽으로 걸어가고, MaxOffNavSeconds가 지나면 그 지점으로 옮긴다.
	 * @return 이번 틱에 이동 입력을 넣을지 여부. InOutMoveVector는 조정된 방향으로 바뀐다.
	 */
	bool ResolveNavSafeMove(
		UNavigationSystemV1& Navigation,
		ACharacter& Character,
		const FVector& TargetLocation,
		float OrbitRadius,
		float RadiusCorrectionStrength,
		float DirectionBase,
		FOrbitNavState& State,
		FVector& InOutMoveVector)
	{
		const FVector PawnLocation = Character.GetActorLocation();
		const FVector NavLocation = Character.GetNavAgentLocation();

		FVector TowardTarget = TargetLocation - PawnLocation;
		TowardTarget.Z = 0.f;
		const bool bHasTowardTarget = TowardTarget.Normalize();

		FNavLocation Projected;
		if (ProjectOnNav(Navigation, Character, NavLocation, PawnNavExtent, Projected))
		{
			State.OffNavSince = -1.0;

			if (ProjectOnNav(Navigation, Character, NavLocation + InOutMoveVector * NavLookahead, CandidateNavExtent, Projected))
			{
				return true;
			}

			// 앞이 막혔다. 반대 방향으로 돌아서 가장자리를 따라 왕복한다.
			FVector ReverseVector;
			if (ComputeOrbitMoveVector(PawnLocation, TargetLocation, OrbitRadius, RadiusCorrectionStrength,
					-DirectionBase * State.DirectionSign, ReverseVector)
				&& ProjectOnNav(Navigation, Character, NavLocation + ReverseVector * NavLookahead, CandidateNavExtent, Projected))
			{
				InOutMoveVector = ReverseVector;
				State.DirectionSign = -State.DirectionSign;
				return true;
			}

			if (bHasTowardTarget
				&& ProjectOnNav(Navigation, Character, NavLocation + TowardTarget * NavLookahead, CandidateNavExtent, Projected))
			{
				InOutMoveVector = TowardTarget;
				return true;
			}

			// 갈 수 있는 방향이 없다. 가장자리에서 멈춘다.
			return false;
		}

		// 여기부터는 이미 NavMesh 밖이다.
		const double Now = Character.GetWorld()->GetTimeSeconds();
		if (State.OffNavSince < 0.0)
		{
			State.OffNavSince = Now;
		}

		if (ProjectOnNav(Navigation, Character, NavLocation, RecoverNavExtent, Projected))
		{
			if (Now - State.OffNavSince >= MaxOffNavSeconds)
			{
				const float HalfHeight = Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
				Character.TeleportTo(Projected.Location + FVector(0.f, 0.f, HalfHeight), Character.GetActorRotation(), false, true);
				if (UCharacterMovementComponent* Movement = Character.GetCharacterMovement())
				{
					Movement->StopMovementImmediately();
				}
				State.OffNavSince = -1.0;
				return false;
			}

			FVector ToNav = Projected.Location - NavLocation;
			ToNav.Z = 0.f;
			if (ToNav.Normalize())
			{
				InOutMoveVector = ToNav;
				return true;
			}
			return false;
		}

		// 가까운 NavMesh가 없다. 목표(플레이어)는 NavMesh 위에 있을 테니 그쪽으로 가서 다시 찾는다.
		if (bHasTowardTarget)
		{
			InOutMoveVector = TowardTarget;
			return true;
		}
		return false;
	}
}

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

    ACharacter* Character = Cast<ACharacter>(Pawn);
    const ACharacter* TargetCharacter = Cast<ACharacter>(TargetActor);
    const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;

    const float PawnRadius = Character ? Character->GetCapsuleComponent()->GetScaledCapsuleRadius() : 0.f;
    const float TargetRadius = TargetCharacter ? TargetCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius() : 0.f;
    const float EffectiveRadius = ClampOrbitRadius(OrbitRadius, PawnRadius, TargetRadius);

    // 풀에서 다시 나온 적이 이전 생의 이탈 시각이나 방향을 물려받지 않도록, 틱이 오래 끊겼으면 비운다.
    UWorld* World = Pawn->GetWorld();
    const double Now = World ? World->GetTimeSeconds() : 0.0;
    FOrbitNavState& NavState = FindOrbitNavState(Pawn);
    if (NavState.LastTickTime < 0.0 || Now - NavState.LastTickTime > 1.0)
    {
        NavState = FOrbitNavState();
    }
    NavState.LastTickTime = Now;

    FVector MoveVector;
    if (!ComputeOrbitMoveVector(PawnLocation, TargetLocation, EffectiveRadius, RadiusCorrectionStrength,
            MoveDirection * NavState.DirectionSign, MoveVector))
    {
        // 목표와 거의 겹쳐 방향을 정할 수 없다. 태스크가 InProgress로 남지 않게 이번 틱은 이동 없이 끝낸다.
        FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
        return;
    }

    bool bApplyInput = true;
    if (Movement && Movement->IsFalling())
    {
        // 낙하 중에는 궤도 입력으로 공중 조종하지 않는다.
        bApplyInput = false;
    }
    else if (Character && Movement && Movement->IsMovingOnGround())
    {
        // NavMesh가 없는 레벨이면 기존처럼 이동한다.
        if (UNavigationSystemV1* Navigation = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr)
        {
            bApplyInput = ResolveNavSafeMove(
                *Navigation, *Character, TargetLocation, EffectiveRadius, RadiusCorrectionStrength,
                MoveDirection, NavState, MoveVector);
        }
    }

    if (bApplyInput)
    {
        Pawn->AddMovementInput(MoveVector, 1.0f);
    }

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

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaOrbitMoveVectorTest,
    "Metropia.Enemy.OrbitNav.MoveVector",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaOrbitMoveVectorTest::RunTest(const FString& Parameters)
{
    FVector Move;

    // 목표 반경 위에서는 접선 방향으로만 움직이고, 방향 부호에 따라 반대로 돈다.
    TestTrue(TEXT("반경 위에서 방향을 계산한다"),
        ComputeOrbitMoveVector(FVector(100, 0, 0), FVector::ZeroVector, 100.f, 0.5f, 1.f, Move));
    TestTrue(TEXT("반시계는 +Y"), Move.Equals(FVector(0, 1, 0), 0.001f));
    ComputeOrbitMoveVector(FVector(100, 0, 0), FVector::ZeroVector, 100.f, 0.5f, -1.f, Move);
    TestTrue(TEXT("시계는 -Y"), Move.Equals(FVector(0, -1, 0), 0.001f));

    // 멀면 안쪽으로, 가까우면 바깥쪽으로 보정한다.
    ComputeOrbitMoveVector(FVector(1000, 0, 0), FVector::ZeroVector, 100.f, 0.5f, 1.f, Move);
    TestTrue(TEXT("멀면 목표 쪽(-X)이 지배한다"), Move.X < 0.f && FMath::Abs(Move.X) > FMath::Abs(Move.Y));
    ComputeOrbitMoveVector(FVector(50, 0, 0), FVector::ZeroVector, 100.f, 0.5f, 1.f, Move);
    TestTrue(TEXT("가까우면 바깥쪽(+X) 성분이 생긴다"), Move.X > 0.f);

    // 높이는 무시하고 항상 정규화된 수평 벡터를 낸다.
    ComputeOrbitMoveVector(FVector(100, 0, 500), FVector::ZeroVector, 100.f, 0.5f, 1.f, Move);
    TestTrue(TEXT("Z 성분이 없다"), FMath::IsNearlyZero(Move.Z));
    TestTrue(TEXT("정규화된다"), FMath::IsNearlyEqual(Move.Size(), 1.f, 0.001f));

    // 겹쳐 있거나 반경이 0이면 방향을 정하지 않는다.
    TestFalse(TEXT("목표와 겹치면 실패한다"),
        ComputeOrbitMoveVector(FVector(10, 10, 0), FVector(10, 10, 300), 100.f, 0.5f, 1.f, Move));
    TestFalse(TEXT("반경이 0이면 실패한다"),
        ComputeOrbitMoveVector(FVector(100, 0, 0), FVector::ZeroVector, 0.f, 0.5f, 1.f, Move));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaOrbitRadiusClampTest,
    "Metropia.Enemy.OrbitNav.RadiusClamp",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaOrbitRadiusClampTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("작은 반경은 두 캡슐 반경과 여유의 합으로 올린다"),
        ClampOrbitRadius(70.f, 42.f, 35.f), 42.f + 35.f + OrbitRadiusMargin);
    TestEqual(TEXT("충분한 반경은 그대로 둔다"), ClampOrbitRadius(500.f, 42.f, 35.f), 500.f);
    TestEqual(TEXT("목표가 캡슐이 없으면 자기 반경만 본다"),
        ClampOrbitRadius(0.f, 42.f, 0.f), 42.f + OrbitRadiusMargin);
    return true;
}
#endif
