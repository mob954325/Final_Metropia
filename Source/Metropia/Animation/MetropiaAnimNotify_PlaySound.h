/*
* [260915] Anim Modifier에서 사운드 설정 지원
*/
// @date 2026-09-15

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaAnimNotify_PlaySound.generated.h"

/**
 * @brief SoundSubSystem 사용하는 notify
 * @author 강성근
 */

UENUM(BlueprintType)
enum class EFootstepSide : uint8 { Left, Right };

UCLASS()
class METROPIA_API UMetropiaAnimNotify_PlaySound : public UAnimNotify
{
	GENERATED_BODY()
public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	void SetSoundSettings(FName InSoundName, float InVolume);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PlaySound")
	FName SoundName;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PlaySound")
	float Volume = 1.0f;
};
