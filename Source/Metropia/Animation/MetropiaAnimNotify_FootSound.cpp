#include "MetropiaAnimNotify_FootSound.h"

#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"

void UMetropiaAnimNotify_FootSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                           const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	
	if (!MeshComp || !MeshComp->GetOwner())
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("Notify::No mesh component!!"));
		return;
	}
	
	// 메트로피아 캐릭터인지 확인하기
	auto* Character = Cast<AMetropiaCharacter>(MeshComp->GetOwner());
	if (IsValid(Character))
	{
		HandlePlaySound(MeshComp, Character->IsRunning());
	}
}

void UMetropiaAnimNotify_FootSound::SetWalkSoundSettings(FName InSoundName, float InVolume)
{
	SoundName_Walk = InSoundName;
	Volume_Walk = InVolume;
}

void UMetropiaAnimNotify_FootSound::SetRunSoundSettings(FName InSoundName, float InVolume)
{
	SoundName_Run = InSoundName;
	Volume_Run = InVolume;
}

void UMetropiaAnimNotify_FootSound::HandlePlaySound(const USkeletalMeshComponent* MeshComp, bool IsRunning)
{
	// Sound Subsystem을 이용해 사운드 재생
	if (IsRunning)
		UMetropiaSoundFunctionLibrary::PlaySFX(MeshComp, SoundName_Run, FVector::Zero(), Volume_Run);
	else
		UMetropiaSoundFunctionLibrary::PlaySFX(MeshComp, SoundName_Walk, FVector::Zero(), Volume_Walk);
	
}


