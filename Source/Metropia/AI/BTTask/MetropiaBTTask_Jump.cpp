#include "MetropiaBTTask_Jump.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Enemy/MetropiaEnemyMimicChest.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

namespace
{
	struct FMetropiaJumpMemory
	{
		FVector StartLocation = FVector::ZeroVector;
		FVector TargetLocation = FVector::ZeroVector;
		FVector GroundLocation = FVector::ZeroVector;
		float ElapsedTime = 0.f;
		TEnumAsByte<EMovementMode> PreviousMovementMode = MOVE_None;
		uint8 PreviousCustomMovementMode = 0;
		bool bMovementModeChanged = false;
		bool bWarningStarted = false;
		bool bFalling = false;
	};
}

UMetropiaBTTask_Jump::UMetropiaBTTask_Jump()
{
	NodeName = TEXT("Jump");
	bNotifyTick = true;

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
	JumpMemory->StartLocation = Pawn->GetActorLocation();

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
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	JumpMemory->ElapsedTime += DeltaSeconds;

	const float RiseEndTime = RiseTime;
	const float HoverEndTime = RiseEndTime + JumpDuration;
	const float FallEndTime = HoverEndTime + FallTime;
	const float ApexZ = JumpMemory->StartLocation.Z + MaxHeight;
	const float MoveAlpha = FMath::Clamp(JumpMemory->ElapsedTime / FallEndTime, 0.f, 1.f);

	// 점프 정점에 도착하면 최종 X/Y 위치의 지면을 한 번만 찾고 예고 원을 표시한다.
	if (JumpMemory->ElapsedTime >= RiseEndTime && !JumpMemory->bWarningStarted)
	{
		if (!GetGroundLocation(Pawn, JumpMemory->TargetLocation, JumpMemory->GroundLocation))
		{
			RestoreMovementMode(Pawn, NodeMemory);
			FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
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
	
	const FVector DeltaMove = TargetLocation - Pawn->GetActorLocation();
	FHitResult MoveHit;
	Pawn->AddActorWorldOffset(
		DeltaMove,
		true,
		&MoveHit,
		ETeleportType::TeleportPhysics);

	FHitResult GroundHit;
	const bool bIsGround = CheckGround(Pawn, GroundHit);

	if (JumpMemory->bFalling && bIsGround)
	{
		if (AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Pawn))
		{
			Mimic->StopJumpWarning();
			Mimic->ApplyJumpLandingDamage(GroundHit.ImpactPoint);
			PlayLandingEffects(Mimic, GroundHit);
		}

		RestoreMovementMode(Pawn, NodeMemory);
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	// FallTime 내 지면 접촉이 없으면 정상 점프로 완료할 수 없다.
	if (JumpMemory->ElapsedTime >= FallEndTime)
	{
		if (AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Pawn))
		{
			Mimic->StopJumpWarning();
		}
		RestoreMovementMode(Pawn, NodeMemory);
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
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

	RestoreMovementMode(Pawn, NodeMemory);

	return Super::AbortTask(OwnerComp, NodeMemory);
}

uint16 UMetropiaBTTask_Jump::GetInstanceMemorySize() const
{
	return sizeof(FMetropiaJumpMemory);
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
			MovementComp->SetMovementMode(
				JumpMemory->PreviousMovementMode,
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
