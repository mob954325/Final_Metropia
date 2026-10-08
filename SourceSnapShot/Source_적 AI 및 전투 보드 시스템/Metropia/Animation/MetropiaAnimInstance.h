/**
 * @class : Animation Blueprint 기본 로직 클래스
 * @details :
 * 		만든 이유? 새로운 Skeletal Mesh의 애니메이션 애셋을 생성할 때
 * 		중복되는 기능을 사용할 수 있게 하기 위함입니다
 * 		아직 내용은 많지 않습니다. 움직임에 대한 로직만 있습니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MetropiaAnimInstance.generated.h"

class UCharacterMovementComponent;
class AMetropiaCharacter;

UCLASS()
class METROPIA_API UMetropiaAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float GroundSpeed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bShouldMove = false;

	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<AMetropiaCharacter> MetropiaCharacter;

	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<UCharacterMovementComponent> MetropiaCharacterMovementComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsFalling = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Aim", meta=(DisplayName="Is Ranged Aiming"))
	bool bIsRangedAiming = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Movement", meta=(DisplayName="Movement Animation Play Rate"))
	float MovementAnimationPlayRate = 1.f;
};
