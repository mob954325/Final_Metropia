/*
* [261001] 탈것 볼륨 안에서 KawaiiPhysics 이동량을 끄는 요청 함수 추가
*/

/**
* @class : Animation Blueprint 기본 로직 클래스
 * @details :
 * 		만든 이유? 새로운 Skeletal Mesh의 애니메이션 애셋을 생성할 때
 * 		중복되는 기능을 사용할 수 있게 하기 위함입니다
 * @authors : 이창진
 * @date 2026-10-01
 */

#include "MetropiaAnimInstance.h"

#include "Metropia/Character/MetropiaCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KismetAnimationLibrary.h"

float UMetropiaAnimInstance::ComputeMovementDirection(const FVector& Velocity, const FRotator& ActorRotation)
{
	return UKismetAnimationLibrary::CalculateDirection(Velocity, ActorRotation);
}

float UMetropiaAnimInstance::AdvanceAimPoseBlendAlpha(
	float CurrentAlpha,
	bool bWantAimPose,
	float DeltaSeconds,
	float BlendInSeconds,
	float BlendOutSeconds)
{
	const float TargetAlpha = bWantAimPose ? 1.f : 0.f;
	// 들어갈 때와 나갈 때 서로 다른 시간을 쓴다. 이 비대칭이 이번 개선의 핵심이다 —
	// 진입은 사격 몽타주가 덮어주므로 짧아도 되지만, 이탈은 그대로 노출되므로 길어야 한다.
	const float BlendSeconds = bWantAimPose ? BlendInSeconds : BlendOutSeconds;

	// 블렌드 시간이 0 이하면 보간 없이 즉시 목표에 도달한다(기존 Select Float와 같은 동작).
	if (BlendSeconds <= 0.f)
	{
		return TargetAlpha;
	}

	// 블렌드 시간은 0↔1 전체 구간을 지나는 데 걸리는 초다.
	// 바깥 Clamp는 목표를 넘어가는 오버슈트를, FMath::Max는 음수 DeltaSeconds에 알파가
	// 뒤로 가는 것을 막는다.
	const float MaxStep = FMath::Max(0.f, DeltaSeconds) / BlendSeconds;
	const float Step = FMath::Clamp(TargetAlpha - CurrentAlpha, -MaxStep, MaxStep);
	return FMath::Clamp(CurrentAlpha + Step, 0.f, 1.f);
}

float UMetropiaAnimInstance::ResolveMovementAnimationPlayRate(
	bool bIsReloading,
	float ReloadPlayRate,
	float DefaultPlayRate)
{
	const float SelectedPlayRate = bIsReloading ? ReloadPlayRate : DefaultPlayRate;
	return FMath::Max(0.f, SelectedPlayRate);
}

void UMetropiaAnimInstance::AddKawaiiMoveIgnoreRequest()
{
	++KawaiiMoveIgnoreRequestCount;
	KawaiiSkelCompMoveScale = FVector::ZeroVector;
}

void UMetropiaAnimInstance::RemoveKawaiiMoveIgnoreRequest()
{
	// 요청 도중 AnimInstance가 새로 만들어지면 카운트가 0부터 다시 시작하므로 음수로 내려가지 않게 막는다.
	KawaiiMoveIgnoreRequestCount = FMath::Max(0, KawaiiMoveIgnoreRequestCount - 1);
	if (KawaiiMoveIgnoreRequestCount == 0)
	{
		KawaiiSkelCompMoveScale = FVector::OneVector;
	}
}

void UMetropiaAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	APawn* OwnerPawn = TryGetPawnOwner();

	// AMetropiaCharacter일 때만 채워진다. AMeropiaCookingLevelCharacter처럼 전투 캐릭터를
	// 상속하지 않는 폰에서는 null로 남고, 조준/재생속도 값은 아래에서 기본값을 쓴다.
	MetropiaCharacter = Cast<AMetropiaCharacter>(OwnerPawn);

	// 이동 값(속도/방향/낙하)은 전투 캐릭터가 아니어도 계산되어야 하므로 폰에서 바로 가져온다.
	MetropiaCharacterMovementComponent = IsValid(OwnerPawn)
		? Cast<UCharacterMovementComponent>(OwnerPawn->GetMovementComponent())
		: nullptr;
}

void UMetropiaAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	APawn* OwnerPawn = TryGetPawnOwner();

	// NativeInitializeAnimation이 폰 셋업보다 먼저 도는 경우가 있어서, 그때 비어버린 캐시를 여기서 다시 채운다.
	// 이걸 안 하면 캐시가 영구히 null로 남아 매 프레임 아래 에러 경로로 빠지고,
	// MovementAnimationPlayRate가 계속 1.0으로 리셋되어 재생속도 조절이 전혀 먹지 않는다.
	if (IsValid(OwnerPawn))
	{
		if (!IsValid(MetropiaCharacterMovementComponent))
		{
			MetropiaCharacterMovementComponent = Cast<UCharacterMovementComponent>(OwnerPawn->GetMovementComponent());
		}

		if (!MetropiaCharacter.Get())
		{
			MetropiaCharacter = Cast<AMetropiaCharacter>(OwnerPawn);
		}
	}

	if (!IsValid(OwnerPawn) || !IsValid(MetropiaCharacterMovementComponent))
	{
		bIsRangedAiming = false;
		bShouldUseAimPose = false;
		AimPoseBlendAlpha = 0.f;
		AimYawOffset = 0.f;
		AimPitchOffset = 0.f;
		UpperBodyAimRotation = FRotator::ZeroRotator;
		MovementAnimationPlayRate = 1.f;
		MovementDirection = 0.f;
		bIsReloading = false;

		// ABP 에디터 프리뷰처럼 폰이 없는 환경에서도 매 프레임 호출되므로 한 번만 남긴다.
		if (!bLoggedMissingOwnerError)
		{
			bLoggedMissingOwnerError = true;
			UE_LOG(LogAnimation, Warning, TEXT("UMetropiaAnimInstance::NativeUpdateAnimation : OwnerPawn 또는 MovementComponent가 없어 이동/조준 값을 기본값으로 둡니다 (이 경고는 인스턴스당 한 번만 표시)"));
		}
		return;
	}
	bLoggedMissingOwnerError = false;

	GroundSpeed = MetropiaCharacterMovementComponent->Velocity.Length();
	bShouldMove = GroundSpeed > 3.0f;
	bIsFalling = MetropiaCharacterMovementComponent->IsFalling();
	MovementDirection = ComputeMovementDirection(MetropiaCharacterMovementComponent->Velocity, OwnerPawn->GetActorRotation());

	// 조준과 이동 재생속도 배수는 전투 캐릭터에만 있는 개념이다. 그 외 폰은 조준하지 않고
	// 재생속도 배수도 쓰지 않으므로 기본값(비조준 / 1배속)으로 둔다.
	const AMetropiaCharacter* CombatCharacter = MetropiaCharacter.Get();
	bIsRangedAiming = IsValid(CombatCharacter) && CombatCharacter->IsRangedAiming();
	bShouldUseAimPose = IsValid(CombatCharacter) && CombatCharacter->ShouldUseAimPose();
	bIsReloading = IsValid(CombatCharacter) && CombatCharacter->IsCombatReloading();

	// 상체를 몸통보다 더 돌려 총이 즉시 커서를 겨냥하게 하는 각도다. ( KAN-698 )
	// ABP의 Transform (Modify) Bone이 이 값을 스파인 yaw에 적용한다.
	AimYawOffset = IsValid(CombatCharacter) ? CombatCharacter->GetAimYawOffset() : 0.f;

	// 하늘을 보고 쏘는 포즈용 각도. 스킬이 켜고 끈다. ( KAN-720 )
	AimPitchOffset = IsValid(CombatCharacter) ? CombatCharacter->GetAimPitchOffset() : 0.f;

	// 위 두 값을 컴포넌트 공간 회전으로 합친 것. 애님 그래프는 이것만 쓰면 된다. ( KAN-720 QA )
	UpperBodyAimRotation = IsValid(CombatCharacter)
		? CombatCharacter->GetUpperBodyAimRotation()
		: FRotator::ZeroRotator;

	const float DefaultMovementAnimationPlayRate = IsValid(CombatCharacter)
		? CombatCharacter->GetCombatMoveAnimationPlayRate()
		: 1.f;
	MovementAnimationPlayRate = ResolveMovementAnimationPlayRate(
		bIsReloading,
		ReloadLowerBodyAnimationPlayRate,
		DefaultMovementAnimationPlayRate);

	AimPoseBlendAlpha = AdvanceAimPoseBlendAlpha(
		AimPoseBlendAlpha,
		bShouldUseAimPose,
		DeltaSeconds,
		AimPoseBlendInSeconds,
		AimPoseBlendOutSeconds);

	// 죽으면 조준 자세와 상체 회전을 바로 끈다. 사망 애니메이션 위에 상체 비틀기가 얹히면 안 되고,
	// 블렌드 아웃은 게임 시간이라 사망 감속 중에는 끝나지 않는다. ( KAN-978 )
	if (IsValid(CombatCharacter) && IMetropiaCombatInterface::Execute_IsDead(CombatCharacter))
	{
		bIsRangedAiming = false;
		bShouldUseAimPose = false;
		AimPoseBlendAlpha = 0.f;
		AimYawOffset = 0.f;
		AimPitchOffset = 0.f;
		UpperBodyAimRotation = FRotator::ZeroRotator;
	}

	// 재장전 상태가 바뀌는 순간에만 실제 적용된 값을 남긴다. 재생속도가 안 먹을 때 어느 단계가 끊겼는지 바로 보인다.
	if (bIsReloading != bLoggedReloadState)
	{
		bLoggedReloadState = bIsReloading;
		UE_LOG(LogAnimation, Warning,
			TEXT("[ReloadPlayRate] bIsReloading=%s MovementAnimationPlayRate=%.4f (ReloadKnob=%.4f Default=%.4f GroundSpeed=%.1f) pawn=%s"),
			bIsReloading ? TEXT("TRUE") : TEXT("false"),
			MovementAnimationPlayRate,
			ReloadLowerBodyAnimationPlayRate,
			DefaultMovementAnimationPlayRate,
			GroundSpeed,
			*GetNameSafe(OwnerPawn));
	}
}
