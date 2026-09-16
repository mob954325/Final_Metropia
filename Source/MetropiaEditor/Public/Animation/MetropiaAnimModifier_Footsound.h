/*
* [260915] Sync Marker 기반 발소리 Notify 자동 생성
*/
// @date 2026-09-15

#pragma once

#include "AnimationModifier.h"
#include "CoreMinimal.h"
#include "MetropiaAnimModifier_Footsound.generated.h"

/**
 * @brief 발소리를 재생하기 위한 AnimModifier
 * @author 강성근
 */
UCLASS()
class METROPIAEDITOR_API UMetropiaAnimModifier_Footsound : public UAnimationModifier
{
	GENERATED_BODY()

public:
	virtual void OnApply_Implementation(UAnimSequence* AnimationSequence) override;
	virtual void OnRevert_Implementation(UAnimSequence* AnimationSequence) override;

protected:
	UPROPERTY(EditAnywhere, Category = "Footsound")
	FName WalkFootSoundName;

	UPROPERTY(EditAnywhere, Category = "Footsound")
	FName RunFootSoundName;

	UPROPERTY(EditAnywhere, Category = "Footsound", meta = (ClampMin = "0.0"))
	float WalkVolume = 1.0f;
	
	UPROPERTY(EditAnywhere, Category = "Footsound", meta = (ClampMin = "0.0"))
	float RunVolume = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Footsound")
	FName FootstepNotifyTrackName = TEXT("FootstepSFX");
};
