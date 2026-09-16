/*
* [260915] Sync Marker 기반 발소리 Notify 자동 생성
*/
// @date 2026-09-15

#include "Animation/MetropiaAnimModifier_Footsound.h"

#include "AnimationBlueprintLibrary.h"
#include "Metropia/Animation/MetropiaAnimNotify_FootSound.h"

void UMetropiaAnimModifier_Footsound::OnApply_Implementation(UAnimSequence* AnimationSequence)
{
	Super::OnApply_Implementation(AnimationSequence);
	if (!IsValid(AnimationSequence))
	{
		return;
	}

	TArray<FName> NotifyTrackNames;
	UAnimationBlueprintLibrary::GetAnimationNotifyTrackNames(AnimationSequence, NotifyTrackNames);
	if (NotifyTrackNames.Contains(FootstepNotifyTrackName))
	{
		UAnimationBlueprintLibrary::RemoveAnimationNotifyEventsByTrack(AnimationSequence, FootstepNotifyTrackName);
	}
	else
	{
		UAnimationBlueprintLibrary::AddAnimationNotifyTrack(AnimationSequence, FootstepNotifyTrackName, FLinearColor::Yellow);
	}

	TArray<FAnimSyncMarker> SyncMarkers;
	UAnimationBlueprintLibrary::GetAnimationSyncMarkers(AnimationSequence, SyncMarkers);

	for (const FAnimSyncMarker& SyncMarker : SyncMarkers)
	{
		if (UMetropiaAnimNotify_FootSound* SoundNotify = Cast<UMetropiaAnimNotify_FootSound>(
			UAnimationBlueprintLibrary::AddAnimationNotifyEvent(
				AnimationSequence,
				FootstepNotifyTrackName,
				SyncMarker.Time,
				UMetropiaAnimNotify_FootSound::StaticClass())))
		{
			SoundNotify->SetWalkSoundSettings(WalkFootSoundName, WalkVolume);
			SoundNotify->SetRunSoundSettings(RunFootSoundName, RunVolume);
		}
	}
}

void UMetropiaAnimModifier_Footsound::OnRevert_Implementation(UAnimSequence* AnimationSequence)
{
	Super::OnRevert_Implementation(AnimationSequence);
	if (!IsValid(AnimationSequence))
	{
		return;
	}

	TArray<FName> NotifyTrackNames;
	UAnimationBlueprintLibrary::GetAnimationNotifyTrackNames(AnimationSequence, NotifyTrackNames);
	if (NotifyTrackNames.Contains(FootstepNotifyTrackName))
	{
		UAnimationBlueprintLibrary::RemoveAnimationNotifyTrack(AnimationSequence, FootstepNotifyTrackName);
	}
}
