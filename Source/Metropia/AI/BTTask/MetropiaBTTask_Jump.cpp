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
	JumpMemory->ElapsedTime = 0.f;
	JumpMemory->bMovementModeChanged = false;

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

	float TargetZ = ApexZ;
	bool bFalling = false;
	
	if (JumpMemory->ElapsedTime < RiseEndTime) // 점프 중 (상승)
	{
		const float RiseAlpha = FMath::Clamp(JumpMemory->ElapsedTime / RiseTime, 0.f, 1.f);
		TargetZ = FMath::Lerp(JumpMemory->StartLocation.Z, ApexZ, RiseAlpha);
	}
	else if (JumpMemory->ElapsedTime >= HoverEndTime - 0.05f) // 떨어지는 중 (하강)
	{
		if (!bFalling)
		{
			// 착지할 지점을 정한다.
			FVector GroundLocation = FVector::Zero();
			GetGroundLocation(Pawn, GroundLocation);
			JumpMemory->GroundLocation = GroundLocation;
			
			bFalling = true;
		}
		
		const float FallAlpha = FMath::Clamp(
			(JumpMemory->ElapsedTime - HoverEndTime) / FallTime,
			0.f,
			1.f);
		TargetZ = FMath::Lerp(ApexZ, JumpMemory->GroundLocation.Z, FallAlpha);
	}
	
	UE_LOG(LogTemp, Error, TEXT("%d"), bFalling);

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

	if (bFalling && bIsGround)
	{
		PlayLandingEffects(
			Cast<AMetropiaEnemyMimicChest>(Pawn),
			GroundHit);

		RestoreMovementMode(Pawn, NodeMemory);
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	// FallTime 내 지면 접촉이 없으면 정상 점프로 완료할 수 없다.
	if (JumpMemory->ElapsedTime >= FallEndTime)
	{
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

bool UMetropiaBTTask_Jump::GetGroundLocation(AActor* Owner, FVector& OutGroundLocation) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector ActorLocation = Owner->GetActorLocation();

	// 액터 위치보다 약간 위에서 시작
	const FVector TraceStart = ActorLocation + FVector(0.0f, 0.0f, 20.0f);

	// 아래 방향으로 1000만큼 검사
	const FVector TraceEnd = TraceStart - FVector(0.0f, 0.0f, 1000.0f);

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
