#include "MetropiaNodemapSound.h"

#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

namespace MetropiaNodemapSound
{
	static const FName ClickSoundId(TEXT("UI_Nodemap_Click"));
	static const FName OpenSoundId(TEXT("UI_Nodemap_Open"));
	static const FName CloseSoundId(TEXT("UI_Nodemap_Close"));
	static const FName MoveSoundId(TEXT("SFX_Nodemap_Move"));
}

FName FMetropiaNodemapSound::GetSoundId(EMetropiaNodemapSoundEvent SoundEvent)
{
	switch (SoundEvent)
	{
	case EMetropiaNodemapSoundEvent::Click:
		return MetropiaNodemapSound::ClickSoundId;
	case EMetropiaNodemapSoundEvent::Open:
		return MetropiaNodemapSound::OpenSoundId;
	case EMetropiaNodemapSoundEvent::Close:
		return MetropiaNodemapSound::CloseSoundId;
	case EMetropiaNodemapSoundEvent::Move:
		return MetropiaNodemapSound::MoveSoundId;
	default:
		return NAME_None;
	}
}

EMetropiaSoundCategory FMetropiaNodemapSound::GetCategory(EMetropiaNodemapSoundEvent SoundEvent)
{
	return SoundEvent == EMetropiaNodemapSoundEvent::Move
		? EMetropiaSoundCategory::SFX
		: EMetropiaSoundCategory::UI;
}

void FMetropiaNodemapSound::Play(
	const UObject* WorldContextObject,
	EMetropiaNodemapSoundEvent SoundEvent,
	float VolumeMultiplier
)
{
	const FName SoundId = GetSoundId(SoundEvent);

	if (SoundId.IsNone())
	{
		return;
	}

	if (GetCategory(SoundEvent) == EMetropiaSoundCategory::SFX)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(WorldContextObject, SoundId, FVector::ZeroVector, VolumeMultiplier);
		return;
	}

	UMetropiaSoundFunctionLibrary::PlayUISound(WorldContextObject, SoundId, VolumeMultiplier);
}
