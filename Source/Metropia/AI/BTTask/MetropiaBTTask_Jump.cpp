#include "MetropiaBTTask_Jump.h"

#include "AIController.h"
#include "Camera/CameraShakeBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#include "Metropia/Components/Character/MetropiaJustDodgeComponent.h"
#include "Metropia/Enemy/MetropiaEnemyMimicChest.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

namespace
{
	// 경로 끝에서 거리를 빼서 코너를 가로지르지 않는 착지점을 구한다.
	void TrimJumpPath(TArray<FVector>& Points, float Offset)
	{
		while (Points.Num() > 1 && Offset > 0.f)
		{
			const int32 Last = Points.Num() - 1;
			const float Length = FVector::Dist2D(Points[Last - 1], Points[Last]);
			if (Length > Offset)
			{
				Points[Last] = FMath::Lerp(Points[Last - 1], Points[Last], (Length - Offset) / Length);
				return;
			}
			Offset -= Length;
			Points.Pop();
		}
	}

	float RemainingJumpPathLength(const TArray<FVector>& Points, int32 Next, const FVector& Current)
	{
		float Length = 0.f;
		FVector Previous = Current;
		for (int32 Index = Next; Index < Points.Num(); ++Index)
		{
			Length += FVector::Dist2D(Previous, Points[Index]);
			Previous = Points[Index];
		}
		return Length;
	}

	// 이동 콜백은 구간별 스윕을 수행하며 막히면 다음 경로점으로 진행하지 않는다.
	template <typename MoveSegment>
	bool FollowJumpPath(const TArray<FVector>& Points, int32& Next, FVector Current,
		float Budget, MoveSegment&& Move)
	{
		while (Points.IsValidIndex(Next))
		{
			FVector Direction = Points[Next] - Current;
			Direction.Z = 0.f;
			const float Distance = Direction.Size();
			if (Distance <= KINDA_SMALL_NUMBER)
			{
				++Next;
				continue;
			}
			if (Budget <= KINDA_SMALL_NUMBER) break;
			const float Step = FMath::Min(Distance, Budget);
			const FVector Delta = Direction / Distance * Step;
			if (!Move(Delta)) return false;
			Current += Delta;
			Budget -= Step;
			if (Step >= Distance) ++Next;
		}
		return true;
	}

	// 플레이어의 저스트 판정 창 컴포넌트. 노티파이(MetropiaAnimNotifyState_JustDodgeWindow)와 같은 전제로
	// 싱글플레이 0번 플레이어를 본다.
	UMetropiaJustDodgeComponent* FindPlayerJustDodge(const UObject* WorldContext)
	{
		const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(WorldContext, 0);
		return IsValid(PlayerPawn) ? PlayerPawn->FindComponentByClass<UMetropiaJustDodgeComponent>() : nullptr;
	}

	struct FMetropiaJumpMemory
	{
		FVector StartLocation = FVector::ZeroVector;
		FVector TargetLocation = FVector::ZeroVector;
		FVector GroundLocation = FVector::ZeroVector;
		float ElapsedTime = 0.f;
		float NavigationElapsedTime = 0.f;
		int32 NextPathPoint = 1;
		bool bUseNavigation = false;
		TEnumAsByte<EMovementMode> PreviousMovementMode = MOVE_None;
		uint8 PreviousCustomMovementMode = 0;
		bool bMovementModeChanged = false;
		bool bWarningStarted = false;
		bool bFalling = false;
		bool bJustDodgeWindowOpened = false;
	};
}

UMetropiaBTTask_Jump::UMetropiaBTTask_Jump()
{
	NodeName = TEXT("Jump");
	bNotifyTick = true;
	bCreateNodeInstance = true;
	NavigationTargetActorKey.AddObjectFilter(this,
		GET_MEMBER_NAME_CHECKED(UMetropiaBTTask_Jump, NavigationTargetActorKey), AActor::StaticClass());

	// FVector 타입의 블랙보드 키만 목표 위치로 선택한다.
	TargetLocationKey.AddVectorFilter(
		this,
		GET_MEMBER_NAME_CHECKED(UMetropiaBTTask_Jump, TargetLocationKey));
}

EBTNodeResult::Type UMetropiaBTTask_Jump::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!IsValid(AIController))
	{
		return EBTNodeResult::Failed;
	}

	APawn* Pawn = AIController->GetPawn();
	if (!IsValid(Pawn) || RiseTime <= KINDA_SMALL_NUMBER || JumpDuration < 0.f ||
		FallTime <= KINDA_SMALL_NUMBER || MaxHeight <= KINDA_SMALL_NUMBER)
	{
		return EBTNodeResult::Failed;
	}

	// 점프 중 이동할 X/Y 위치를 가져오기 위해 블랙보드 컴포넌트를 사용한다.
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!IsValid(BlackboardComp) || TargetLocationKey.SelectedKeyName.IsNone())
	{
		return EBTNodeResult::Failed;
	}

	FMetropiaJumpMemory* JumpMemory = reinterpret_cast<FMetropiaJumpMemory*>(NodeMemory);
	JumpPathPoints.Reset();
	JumpMemory->bUseNavigation = bUseNavigationForMimic && Pawn->IsA<AMetropiaEnemyMimicChest>();
	JumpMemory->NavigationElapsedTime = 0.f;
	JumpMemory->NextPathPoint = 1;
	JumpMemory->StartLocation = Pawn->GetActorLocation();

	// 실패 직후 공중에서 다시 시작하면 상승 높이가 누적될 수 있다.
	const ACharacter* JumpCharacter = Cast<ACharacter>(Pawn);
	if (JumpMemory->bUseNavigation && JumpCharacter &&
		!JumpCharacter->GetCharacterMovement()->IsMovingOnGround())
	{
		return EBTNodeResult::Failed;
	}

	const FVector BlackboardTargetLocation = BlackboardComp->GetValueAsVector(TargetLocationKey.SelectedKeyName);
	FVector ToTarget = BlackboardTargetLocation - JumpMemory->StartLocation;
	ToTarget.Z = 0.f;

	const float HorizontalDistance = ToTarget.Size();
	const float AdjustedDistance = FMath::Max(0.f, HorizontalDistance - FMath::Max(0.f, LandingOffset));
	JumpMemory->TargetLocation = JumpMemory->StartLocation + ToTarget.GetSafeNormal() * AdjustedDistance;
	JumpMemory->TargetLocation.Z = BlackboardTargetLocation.Z;
	JumpMemory->GroundLocation = FVector::ZeroVector;
	JumpMemory->ElapsedTime = 0.f;
	JumpMemory->bMovementModeChanged = false;
	JumpMemory->bWarningStarted = false;
	JumpMemory->bFalling = false;
	JumpMemory->bJustDodgeWindowOpened = false;

	if (JumpMemory->bUseNavigation)
	{
		AActor* TargetActor = NavigationTargetActorKey.SelectedKeyName.IsNone() ? nullptr :
			Cast<AActor>(BlackboardComp->GetValueAsObject(NavigationTargetActorKey.SelectedKeyName));
		const FVector Goal = IsValid(TargetActor) ? TargetActor->GetActorLocation() : BlackboardTargetLocation;
		if (!UpdateNavigationPath(Pawn, Goal, NodeMemory))
		{
			return EBTNodeResult::Failed;
		}
	}

	AIController->StopMovement();

	// 수동 Z축 이동 중 CharacterMovement의 중력 적용을 막기 위해 이동 모드를 임시 변경한다.
	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
		{
			JumpMemory->PreviousMovementMode = MovementComp->MovementMode;
			JumpMemory->PreviousCustomMovementMode = MovementComp->CustomMovementMode;
			JumpMemory->bMovementModeChanged = true;
			MovementComp->StopMovementImmediately();
			MovementComp->SetMovementMode(MOVE_Flying);
		}
	}
	
	// 이동 방향을 바라본다. (바로 바라본다)
	FVector LookDirection = JumpMemory->TargetLocation - Pawn->GetActorLocation();
	LookDirection.Z = 0.f;
	if (!LookDirection.IsNearlyZero())
	{
		Pawn->SetActorRotation(LookDirection.Rotation());
	}
	
	return EBTNodeResult::InProgress;
}

void UMetropiaBTTask_Jump::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* Pawn = IsValid(AIController) ? AIController->GetPawn() : nullptr;
	FMetropiaJumpMemory* JumpMemory = reinterpret_cast<FMetropiaJumpMemory*>(NodeMemory);

	if (!IsValid(Pawn))
	{
		FinishJump(OwnerComp, Pawn, NodeMemory, EBTNodeResult::Failed);
		return;
	}

	const float PreviousElapsedTime = JumpMemory->ElapsedTime;
	JumpMemory->ElapsedTime += DeltaSeconds;
	JumpMemory->NavigationElapsedTime += DeltaSeconds;

	// 예고가 시작되면 경로와 착지점을 고정하고 이후에는 목표를 추적하지 않는다.
	if (JumpMemory->bUseNavigation && !JumpMemory->bWarningStarted &&
		JumpMemory->ElapsedTime < RiseTime &&
		JumpMemory->NavigationElapsedTime >= FMath::Max(0.01f, NavigationUpdateInterval))
	{
		UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
		if (!IsValid(Blackboard))
		{
			FinishJump(OwnerComp, Pawn, NodeMemory, EBTNodeResult::Failed);
			return;
		}
		AActor* TargetActor = NavigationTargetActorKey.SelectedKeyName.IsNone() ? nullptr :
			Cast<AActor>(Blackboard->GetValueAsObject(NavigationTargetActorKey.SelectedKeyName));
		const FVector Goal = IsValid(TargetActor) ? TargetActor->GetActorLocation() :
			Blackboard->GetValueAsVector(TargetLocationKey.SelectedKeyName);
		if (!UpdateNavigationPath(Pawn, Goal, NodeMemory))
		{
			FinishJump(OwnerComp, Pawn, NodeMemory, EBTNodeResult::Failed);
			return;
		}
	}

	const float RiseEndTime = RiseTime;
	const float HoverEndTime = RiseEndTime + JumpDuration;
	const float FallEndTime = HoverEndTime + FallTime;
	const float ApexZ = JumpMemory->StartLocation.Z + MaxHeight;
	const float MoveAlpha = FMath::Clamp(JumpMemory->ElapsedTime / FallEndTime, 0.f, 1.f);

	// 착지 피해가 나가기 직전에 저스트 판정 창을 연다. 피해는 늦어도 FallEndTime에 나가므로
	// 그 시각에서 거슬러 올라가 연다. 지면에 먼저 닿아 끝나면 FinishJump가 창을 닫는다.
	if (bOpenJustDodgeWindow && !JumpMemory->bJustDodgeWindowOpened)
	{
		const float WindowDuration = FMath::Min(JustDodgeWindowDuration, FallTime);
		if (JumpMemory->ElapsedTime >= FallEndTime - WindowDuration)
		{
			JumpMemory->bJustDodgeWindowOpened = true;
			if (UMetropiaJustDodgeComponent* JustDodge = FindPlayerJustDodge(Pawn))
			{
				JustDodge->OpenWindow(Pawn, WindowDuration, JustDodgeMaxDistance);
			}
		}
	}

	// 점프 정점에 도착하면 최종 X/Y 위치의 지면을 한 번만 찾고 예고 원을 표시한다.
	if (JumpMemory->ElapsedTime >= RiseEndTime && !JumpMemory->bWarningStarted)
	{
		if (!GetGroundLocation(Pawn, JumpMemory->TargetLocation, JumpMemory->GroundLocation))
		{
			FinishJump(OwnerComp, Pawn, NodeMemory, EBTNodeResult::Failed);
			return;
		}

		JumpMemory->bWarningStarted = true;
		if (AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Pawn))
		{
			Mimic->StartJumpWarning(
				JumpMemory->GroundLocation,
				FMath::Max(0.f, HoverEndTime - JumpMemory->ElapsedTime));
		}
	}

	float TargetZ = ApexZ;
	
	if (JumpMemory->ElapsedTime < RiseEndTime) // 점프 중 (상승)
	{
		const float RiseAlpha = FMath::Clamp(JumpMemory->ElapsedTime / RiseTime, 0.f, 1.f);
		TargetZ = FMath::Lerp(JumpMemory->StartLocation.Z, ApexZ, RiseAlpha);
	}
	else if (JumpMemory->ElapsedTime >= HoverEndTime) // 예고 원이 전부 커진 뒤 하강
	{
		JumpMemory->bFalling = true;
		
		const float FallAlpha = FMath::Clamp(
			(JumpMemory->ElapsedTime - HoverEndTime) / FallTime,
			0.f,
			1.f);
		// 액터 원점은 캡슐 중앙이다. 바닥 높이보다 캡슐 반높이만큼 위에서 낙하를 마쳐야
		// 예고한 X/Y에 도착하기 전에 캡슐이 지면에 닿아 피해 위치가 어긋나지 않는다.
		const ACharacter* Character = Cast<ACharacter>(Pawn);
		const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
		const float LandingCenterZ = JumpMemory->GroundLocation.Z +
			(Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f);
		TargetZ = FMath::Lerp(ApexZ, LandingCenterZ, FallAlpha);
	}
	
	// 목표 FVector의 Z는 사용하지 않고 전체 점프 시간 동안 X/Y만 목표 위치로 보간한다.
	FVector TargetLocation = FMath::Lerp(JumpMemory->StartLocation, JumpMemory->TargetLocation, MoveAlpha);
	TargetLocation.Z = TargetZ - 2.f; // 좀 더 밑까지 검사하기 (2.f)
	
	FHitResult MoveHit;
	if (JumpMemory->bUseNavigation)
	{
		const float RemainingTime = FMath::Max(KINDA_SMALL_NUMBER, FallEndTime - PreviousElapsedTime);
		const float MoveBudget = RemainingJumpPathLength(JumpPathPoints, JumpMemory->NextPathPoint,
			Pawn->GetActorLocation()) * FMath::Clamp(DeltaSeconds / RemainingTime, 0.f, 1.f);
		// 각 구간을 별도로 스윕하여 큰 프레임에서도 코너를 직선으로 가로지르지 않는다.
		if (!FollowJumpPath(JumpPathPoints, JumpMemory->NextPathPoint, Pawn->GetActorLocation(), MoveBudget,
			[Pawn, &MoveHit](const FVector& Delta)
			{
				Pawn->SetActorRotation(Delta.Rotation());
				Pawn->AddActorWorldOffset(Delta, true, &MoveHit, ETeleportType::TeleportPhysics);
				return !MoveHit.bBlockingHit;
			}))
		{
			FinishJump(OwnerComp, Pawn, NodeMemory, EBTNodeResult::Failed);
			return;
		}
		Pawn->AddActorWorldOffset(FVector(0.f, 0.f, TargetLocation.Z - Pawn->GetActorLocation().Z),
			true, &MoveHit, ETeleportType::TeleportPhysics);
	}
	else
	{
		Pawn->AddActorWorldOffset(TargetLocation - Pawn->GetActorLocation(), true, &MoveHit, ETeleportType::TeleportPhysics);
	}

	FHitResult GroundHit;
	const bool bIsGround = CheckGround(Pawn, GroundHit);

	// 짧은 바닥 레이가 먼저 닿아도 예고한 수평 위치까지 이동한 뒤 착지한다.
	if (JumpMemory->bFalling && bIsGround && (!JumpMemory->bUseNavigation ||
		FVector::Dist2D(Pawn->GetActorLocation(), JumpMemory->TargetLocation) <= 5.f))
	{
		if (AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Pawn))
		{
			Mimic->ApplyJumpLandingDamage(GroundHit.ImpactPoint);
			PlayLandingEffects(Mimic, GroundHit);
		}

		FinishJump(OwnerComp, Pawn, NodeMemory, EBTNodeResult::Succeeded);
		return;
	}

	if (JumpMemory->bUseNavigation && MoveHit.bBlockingHit)
	{
		FinishJump(OwnerComp, Pawn, NodeMemory, EBTNodeResult::Failed);
		return;
	}

	// FallTime 내 지면 접촉이 없으면 정상 점프로 완료할 수 없다.
	if (JumpMemory->ElapsedTime >= FallEndTime)
	{
		if (AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Pawn))
		{
			Mimic->ApplyJumpLandingDamage(GroundHit.ImpactPoint);
			PlayLandingEffects(Mimic, GroundHit);
		}
		
		FinishJump(OwnerComp, Pawn, NodeMemory, EBTNodeResult::Failed);
	}
}

EBTNodeResult::Type UMetropiaBTTask_Jump::AbortTask(
	UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* Pawn = IsValid(AIController) ? AIController->GetPawn() : nullptr;
	if (AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Pawn))
	{
		Mimic->StopJumpWarning();
	}

	CloseJustDodgeWindow(Pawn);
	RestoreMovementMode(Pawn, NodeMemory);
	JumpPathPoints.Reset();

	return Super::AbortTask(OwnerComp, NodeMemory);
}

uint16 UMetropiaBTTask_Jump::GetInstanceMemorySize() const
{
	return sizeof(FMetropiaJumpMemory);
}

bool UMetropiaBTTask_Jump::UpdateNavigationPath(APawn* Pawn, const FVector& Goal, uint8* NodeMemory)
{
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld());
	if (!Navigation) return false;
	
	FMetropiaJumpMemory* Memory = reinterpret_cast<FMetropiaJumpMemory*>(NodeMemory);
	const ACharacter* Character = Cast<ACharacter>(Pawn);
	const float HalfHeight = Character ? Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
	
	// 공중의 현재 높이를 투영하지 않고 출발 지면 높이를 사용한다.
	FVector GroundStart = Pawn->GetActorLocation();
	GroundStart.Z = Memory->StartLocation.Z - HalfHeight;
	
	const FVector Extent(FMath::Max(1.f, NavigationProjectionExtent));
	const FNavAgentProperties& Agent = Pawn->GetNavAgentPropertiesRef();
	FNavLocation Start, End;
	
	if (!Navigation->ProjectPointToNavigation(GroundStart, Start, Extent, &Agent) ||
		!Navigation->ProjectPointToNavigation(Goal, End, Extent, &Agent)) return false;
	
	// 출발점이 장애물 건너편에 투영되면 첫 구간부터 벽을 통과하게 되므로 거부한다.
	if (FVector::Dist2D(GroundStart, Start.Location) > 5.f) return false;
	UNavigationPath* Path = Navigation->FindPathToLocationSynchronously(Pawn->GetWorld(), Start.Location, End.Location, Pawn);
	
	if (!IsValid(Path) || !Path->IsValid() || Path->IsPartial() || Path->PathPoints.Num() < 2) return false;
	
	JumpPathPoints = Path->PathPoints;
	TrimJumpPath(JumpPathPoints, FMath::Max(0.f, LandingOffset));
	Memory->NextPathPoint = 1;
	Memory->NavigationElapsedTime = 0.f;
	Memory->TargetLocation = JumpPathPoints.Last();
	
	return true;
}

void UMetropiaBTTask_Jump::FinishJump(UBehaviorTreeComponent& OwnerComp, APawn* Pawn,
	uint8* NodeMemory, EBTNodeResult::Type Result)
{
	if (AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Pawn)) Mimic->StopJumpWarning();
	CloseJustDodgeWindow(Pawn);
	RestoreMovementMode(Pawn, NodeMemory);
	JumpPathPoints.Reset();
	FinishLatentTask(OwnerComp, Result);
}

void UMetropiaBTTask_Jump::CloseJustDodgeWindow(APawn* Pawn) const
{
	if (!bOpenJustDodgeWindow || !IsValid(Pawn))
	{
		return;
	}

	// 소비됐거나 열린 적이 없으면 아무 일도 일어나지 않는다.
	if (UMetropiaJustDodgeComponent* JustDodge = FindPlayerJustDodge(Pawn))
	{
		JustDodge->CloseWindow(Pawn);
	}
}

void UMetropiaBTTask_Jump::RestoreMovementMode(APawn* Pawn, uint8* NodeMemory)
{
	FMetropiaJumpMemory* JumpMemory = reinterpret_cast<FMetropiaJumpMemory*>(NodeMemory);
	
	if (!IsValid(Pawn) || !JumpMemory->bMovementModeChanged)
	{
		return;
	}

	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
		{
			FHitResult GroundHit;
			const bool bNeedsFall = JumpMemory->bUseNavigation &&
				JumpMemory->PreviousMovementMode == MOVE_Walking && !CheckGround(Pawn, GroundHit);
			MovementComp->SetMovementMode(bNeedsFall ? MOVE_Falling : JumpMemory->PreviousMovementMode.GetValue(),
				JumpMemory->PreviousCustomMovementMode);
		}
	}

	JumpMemory->bMovementModeChanged = false;
}

/**
 * @brief 착지 시 실행할 함수로 카메라 쉐이크, 사운드, 데칼을 생성한다.
 * @author 이성호
 */
void UMetropiaBTTask_Jump::PlayLandingEffects(
	AMetropiaEnemyMimicChest* Mimic,
	const FHitResult& LandingHit) const
{
	if (!IsValid(Mimic))
	{
		return;
	}

	// 1. 카메라 쉐이크
	if (TSubclassOf<UCameraShakeBase> CameraShakeClass = Mimic->GetLandingCameraShakeClass())
	{
		const float InnerRadius = FMath::Max(0.f, Mimic->GetLandingCameraShakeInnerRadius());
		const float OuterRadius = FMath::Max(InnerRadius, Mimic->GetLandingCameraShakeOuterRadius());
		const float Falloff = FMath::Max(0.f, Mimic->GetLandingCameraShakeFalloff());
		
		// 착지 지점을 진원으로 싱글플레이 카메라 쉐이크를 재생한다.
		UGameplayStatics::PlayWorldCameraShake(
			Mimic,
			CameraShakeClass,
			LandingHit.ImpactPoint,
			InnerRadius,
			OuterRadius,
			Falloff);
	}

	// 2. 데칼 생성
	if (UMaterialInterface* DecalMaterial = Mimic->GetLandingDecalMaterial())
	{
		// 실제 착지 위치와 바닥 노멀을 사용해 경사면에도 맞는 데칼을 생성한다.
		UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(
			Mimic->GetWorld(),
			DecalMaterial,
			Mimic->GetLandingDecalSize(),
			LandingHit.ImpactPoint,
			FRotationMatrix::MakeFromX(-LandingHit.ImpactNormal).Rotator());

		if (IsValid(Decal))
		{
			Decal->SetFadeOut(
				Mimic->GetLandingDecalFadeStartDelay(),
				Mimic->GetLandingDecalFadeDuration(),
				true);
		}
	}

	const FName LandingSoundId = Mimic->GetLandingSoundId();
	if (!LandingSoundId.IsNone())
	{
		// 프로젝트 사운드 ID로 미믹 착지 SFX를 재생한다.
		UMetropiaSoundFunctionLibrary::PlaySFX(
			Mimic,
			LandingSoundId,
			LandingHit.ImpactPoint);
	}
}

bool UMetropiaBTTask_Jump::CheckGround(APawn* Pawn, FHitResult& OutHit)
{
	ACharacter* Character = Cast<ACharacter>(Pawn);
	UCapsuleComponent* Capsule =
		Character ? Character->GetCapsuleComponent() : nullptr;

	if (Capsule)
	{
		const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
		const FVector CapsuleBottom = Capsule->GetComponentLocation() - FVector(0.f, 0.f, HalfHeight);
		constexpr float LandingCheckDistance = 10.f;

		FCollisionQueryParams Params(
			SCENE_QUERY_STAT(MetropiaJumpGroundCheck),
			false,
			Pawn);

		// 레이로 바닥 판정
		FHitResult GroundHit;
		const bool bGroundHit =
			Pawn->GetWorld()->LineTraceSingleByChannel(
				GroundHit,
				CapsuleBottom + FVector(0.f, 0.f, 2.f),
				CapsuleBottom - FVector(0.f, 0.f, LandingCheckDistance),
				ECC_Visibility,
				Params);

		const bool bLanded = bGroundHit && GroundHit.ImpactNormal.Z > KINDA_SMALL_NUMBER;
		
		OutHit = GroundHit;		
		return bLanded;
	}
	
	return false; // 충돌체가 없음.
}

bool UMetropiaBTTask_Jump::GetGroundLocation(AActor* Owner, const FVector& TargetLocation, FVector& OutGroundLocation) const
{
	UWorld* World = IsValid(Owner) ? Owner->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	// 목표 X/Y의 바닥을 미리 찾아 원의 중심과 낙하 높이에 함께 사용한다.
	const float TraceStartZ = FMath::Max(Owner->GetActorLocation().Z + MaxHeight, TargetLocation.Z) + 20.f;
	const FVector TraceStart(TargetLocation.X, TargetLocation.Y, TraceStartZ);
	const FVector TraceEnd = TraceStart - FVector(0.f, 0.f, 2000.f);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Owner);

	FHitResult HitResult;

	const bool bHit = World->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);

	if (bHit)
	{
		OutGroundLocation = HitResult.ImpactPoint;
		return true;
	}

	return false;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaJumpNavigationCornersTest,
	"Metropia.Enemy.Mimic.JumpNavigation.CornersAndBlocking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaJumpNavigationCornersTest::RunTest(const FString& Parameters)
{
	const TArray<FVector> Points = { FVector::ZeroVector, FVector(100, 0, 0), FVector(100, 100, 0) };
	FVector Current(0, 0, 50);
	int32 Next = 1;
	TArray<FVector> Segments;
	TestTrue(TEXT("큰 프레임에서도 코너 구간을 나누어 이동한다"),
		FollowJumpPath(Points, Next, Current, 150.f, [&Current, &Segments](const FVector& Delta)
		{
			Segments.Add(Delta);
			Current += Delta;
			return true;
		}));
	TestEqual(TEXT("코너를 두 구간으로 통과한다"), Segments.Num(), 2);
	TestTrue(TEXT("경로 위 위치와 점프 높이를 유지한다"), Current.Equals(FVector(100, 50, 50)));
	TestEqual(TEXT("다음 코너가 선택된다"), Next, 2);
	TestTrue(TEXT("남은 경로 거리를 계산한다"),
		FMath::IsNearlyEqual(RemainingJumpPathLength(Points, Next, Current), 50.f));
	TestFalse(TEXT("장애물에 막히면 이동을 종료한다"),
		FollowJumpPath(Points, Next, Current, 50.f, [](const FVector&) { return false; }));
	TestEqual(TEXT("막힌 구간을 완료로 처리하지 않는다"), Next, 2);
	FollowJumpPath(Points, Next, Current, 1000.f, [&Current](const FVector& Delta)
	{
		Current += Delta;
		return true;
	});
	TestTrue(TEXT("큰 이동량도 끝점을 지나치지 않는다"), Current.Equals(FVector(100, 100, 50)));
	TestEqual(TEXT("마지막 경로점까지 완료한다"), Next, Points.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaJumpNavigationOffsetTest,
	"Metropia.Enemy.Mimic.JumpNavigation.LandingOffset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaJumpNavigationOffsetTest::RunTest(const FString& Parameters)
{
	const TArray<FVector> Original = { FVector::ZeroVector, FVector(100, 0, 0), FVector(100, 100, 0) };
	TArray<FVector> Points = Original;
	TrimJumpPath(Points, 50.f);
	TestEqual(TEXT("마지막 구간 안에서 착지점을 줄인다"), Points.Last(), FVector(100, 50, 0));
	Points = Original;
	TrimJumpPath(Points, 120.f);
	TestEqual(TEXT("오프셋이 코너를 넘으면 이전 구간에 착지한다"), Points.Last(), FVector(80, 0, 0));
	TestEqual(TEXT("사용하지 않는 마지막 구간은 제거한다"), Points.Num(), 2);
	Points = Original;
	TrimJumpPath(Points, 1000.f);
	TestEqual(TEXT("목표가 가까우면 출발 지점에 머문다"), Points.Num(), 1);
	TestEqual(TEXT("경로보다 큰 오프셋도 출발점 밖으로 이동하지 않는다"), Points.Last(), FVector::ZeroVector);
	return true;
}
#endif
