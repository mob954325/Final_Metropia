/**
* @class : Animation Blueprint 기본 로직 클래스
 * @details :
 * 		만든 이유? 새로운 Skeletal Mesh의 애니메이션 애셋을 생성할 때
 * 		중복되는 기능을 사용할 수 있게 하기 위함입니다
 * @authors : 이창진
 */

#include "MetropiaAnimInstance.h"

#include "Metropia/Character/MetropiaCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

void UMetropiaAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	MetropiaCharacter = Cast<AMetropiaCharacter>(TryGetPawnOwner());
	if (IsValid(MetropiaCharacter) == false) return;
	MetropiaCharacterMovementComponent = Cast<UCharacterMovementComponent>(MetropiaCharacter->GetMovementComponent());
}

void UMetropiaAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!IsValid(MetropiaCharacter) || !IsValid(MetropiaCharacterMovementComponent))
	{
		bIsRangedAiming = false;
		MovementAnimationPlayRate = 1.f;
		UE_LOG(LogAnimation, Error, TEXT("UMetropiaAnimInstance::NativeUpdateAnimation : MetropiaCharacter, MetropiaCharacterMovementComponent not assign"));
		return;
	}

	GroundSpeed = MetropiaCharacterMovementComponent->Velocity.Length();
	bShouldMove = GroundSpeed > 3.0f;
	bIsFalling = MetropiaCharacterMovementComponent->IsFalling();
	bIsRangedAiming = MetropiaCharacter->IsRangedAiming();
	MovementAnimationPlayRate = MetropiaCharacter->GetCombatMoveAnimationPlayRate();
}
