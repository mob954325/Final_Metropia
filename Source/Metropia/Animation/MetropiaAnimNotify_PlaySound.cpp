#include "MetropiaAnimNotify_PlaySound.h"

#include "Metropia/Audio/MetropiaSoundSubsystem.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaAnimNotify_PlaySound::SetSoundSettings(FName InSoundName, float InVolume)
{
	SoundName = InSoundName;
	Volume = InVolume;
}

void UMetropiaAnimNotify_PlaySound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (!MeshComp || !MeshComp->GetOwner())
	{
		UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this, TEXT("Notify::No mesh component!!"));
		return;
	}
	
	// Sound Subsystem을 이용해 사운드 재생
	UMetropiaSoundFunctionLibrary::PlaySFX(GetWorld(), SoundName, FVector::Zero(), Volume);
}
