#include "MetropiaCombatMouseChasing.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaCombatMouseChasing::UMetropiaCombatMouseChasing()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMetropiaCombatMouseChasing::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<AMetropiaCharacter>(GetOwner());
	if (!bOverrideMovementRotation || !OwnerCharacter.IsValid())
	{
		return;
	}

	OwnerCharacter->bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* CharacterMovement = OwnerCharacter->GetCharacterMovement())
	{
		CharacterMovement->bOrientRotationToMovement = false;
		CharacterMovement->bUseControllerDesiredRotation = false;
	}
	
	// 컴포넌트 활성화시키는 코드 추가했습니다. - 260616 성근
	SetActive(true);
}

void UMetropiaCombatMouseChasing::FaceMouseTarget(float DeltaTime)
{
	// 컴포넌트 비활성화시 리턴되게 수정했습니다. - 260616 성근
	// 사유 : 컴포넌트  DeActivate 시켜도 이 함수가 계속 작동함
	if (!IsActive() || !bEnableMouseChasing)
	{
		return;
	}

	AMetropiaCharacter* MetropiaCharacter = OwnerCharacter.Get();
	if (!MetropiaCharacter)
	{
		MetropiaCharacter = Cast<AMetropiaCharacter>(GetOwner());
		OwnerCharacter = MetropiaCharacter;
	}

	if (!MetropiaCharacter || !MetropiaCharacter->IsLocallyControlled())
	{
		return;
	}

	// 구르기 중이거나 스킬 몽타주 재생 중(State.SkillCasting)에는 마우스 방향으로 돌지 않는다.
	if (ShouldSkipFacingUpdate(IsOwnerRolling()) || IsOwnerCastingSkill())
	{
		return;
	}

	FVector TargetLocation = FVector::ZeroVector;
	if (!GetMouseTargetLocation(TargetLocation))
	{
		return;
	}

	FaceTargetLocal(TargetLocation, DeltaTime, /*bAllowAimSlowdown=*/true);

	if (MetropiaCharacter->HasAuthority())
	{
		return;
	}

	ServerUpdateElapsedTime += DeltaTime;
	if (ServerUpdateElapsedTime >= ServerUpdateInterval)
	{
		ServerUpdateElapsedTime = 0.f;
		ServerFaceMouseTarget(TargetLocation);
	}
}

bool UMetropiaCombatMouseChasing::GetMouseTargetLocation(FVector& OutTargetLocation) const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return false;
	}

	APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController());
	if (!PlayerController)
	{
		return false;
	}

	FHitResult CursorHit;
	PlayerController->GetHitResultUnderCursor(MouseTraceChannel.GetValue(), true, CursorHit);

	// 총알(UMetropiaRangedAttack)과 동일한 하이브리드 조준점을 사용해 캐릭터 회전이 실제 탄착 방향과 일치하도록 한다.
	if (!CursorHit.TraceStart.Equals(CursorHit.TraceEnd))
	{
		const float CharacterZ = OwnerPawn->GetActorLocation().Z;
		OutTargetLocation = UMetropiaMathLibrary::CalculateHybridAimPosition(CursorHit, CharacterZ);
		return true;
	}

	FVector MouseWorldLocation = FVector::ZeroVector;
	FVector MouseWorldDirection = FVector::ZeroVector;
	if (PlayerController->DeprojectMousePositionToWorld(MouseWorldLocation, MouseWorldDirection))
	{
		OutTargetLocation = MouseWorldLocation + MouseWorldDirection * MouseTraceFallbackDistance;
		return true;
	}

	return false;
}

void UMetropiaCombatMouseChasing::FaceTargetLocal(const FVector& TargetLocation, float DeltaTime, bool bAllowAimSlowdown) const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	FRotator DesiredRotation;
	if (!UMetropiaMathLibrary::TryMakeFacingRotation(Owner->GetActorLocation(), TargetLocation, DesiredRotation))
	{
		return;
	}

	const bool bIsAiming = bAllowAimSlowdown && IsOwnerAiming();
	const FRotator FinalRotation = ComputeFacingRotation(Owner->GetActorRotation(), DesiredRotation, DeltaTime, bIsAiming, AimingRotationInterpSpeed, AimingSnapThresholdDegrees);
	Owner->SetActorRotation(FinalRotation);
}

void UMetropiaCombatMouseChasing::ServerFaceMouseTarget_Implementation(const FVector& TargetLocation)
{
	FaceTargetLocal(TargetLocation, 0.f, /*bAllowAimSlowdown=*/false);
}

bool UMetropiaCombatMouseChasing::ShouldSkipFacingUpdate(bool bHasRollingTag)
{
	return bHasRollingTag;
}

bool UMetropiaCombatMouseChasing::IsOwnerRolling() const
{
	const AMetropiaCharacter* MetropiaCharacter = OwnerCharacter.Get();
	if (!MetropiaCharacter)
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = MetropiaCharacter->GetAbilitySystemComponent();
	if (!AbilitySystemComponent)
	{
		return false;
	}

	return AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Rolling);
}

bool UMetropiaCombatMouseChasing::IsOwnerCastingSkill() const
{
	const AMetropiaCharacter* MetropiaCharacter = OwnerCharacter.Get();
	if (!MetropiaCharacter)
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = MetropiaCharacter->GetAbilitySystemComponent();
	if (!AbilitySystemComponent)
	{
		return false;
	}

	return AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_SkillCasting);
}

bool UMetropiaCombatMouseChasing::IsOwnerAiming() const
{
	const AMetropiaCharacter* MetropiaCharacter = OwnerCharacter.Get();
	return MetropiaCharacter && MetropiaCharacter->IsRangedAiming();
}

FRotator UMetropiaCombatMouseChasing::ComputeFacingRotation(
	const FRotator& CurrentRotation,
	const FRotator& DesiredRotation,
	float DeltaTime,
	bool bIsAiming,
	float AimingRotationInterpSpeed,
	float AimingSnapThresholdDegrees)
{
	if (!bIsAiming)
	{
		return DesiredRotation;
	}

	const float YawDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentRotation.Yaw, DesiredRotation.Yaw));
	if (YawDelta >= AimingSnapThresholdDegrees)
	{
		return DesiredRotation;
	}

	return FMath::RInterpConstantTo(CurrentRotation, DesiredRotation, DeltaTime, AimingRotationInterpSpeed);
}
