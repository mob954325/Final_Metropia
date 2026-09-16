#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaAnimNotify_FootSound.generated.h"

/**
 * @brief 애니메이션 시퀀스에 사용할 FootSound 노티파이
 * @author 강성근
 */

UCLASS()
class METROPIA_API UMetropiaAnimNotify_FootSound : public UAnimNotify
{
	GENERATED_BODY()
public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	void SetWalkSoundSettings(FName InSoundName, float InVolume);
	void SetRunSoundSettings(FName InSoundName, float InVolume);
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootSound")
	FName SoundName_Walk;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootSound")
	FName SoundName_Run;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootSound")
	float Volume_Walk = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FootSound")
	float Volume_Run = 1.0f;
	
private:
	void HandlePlaySound(const USkeletalMeshComponent* MeshComp, bool IsRunning = false);
};
