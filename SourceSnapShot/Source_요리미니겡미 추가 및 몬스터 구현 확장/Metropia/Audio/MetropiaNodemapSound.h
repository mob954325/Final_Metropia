#pragma once

#include "CoreMinimal.h"
#include "Metropia/Audio/MetropiaSoundTypes.h"

enum class EMetropiaNodemapSoundEvent : uint8
{
	Click,
	Open,
	Close,
	Move
};

class METROPIA_API FMetropiaNodemapSound
{
public:
	static FName GetSoundId(EMetropiaNodemapSoundEvent SoundEvent);
	static EMetropiaSoundCategory GetCategory(EMetropiaNodemapSoundEvent SoundEvent);
	static void Play(const UObject* WorldContextObject, EMetropiaNodemapSoundEvent SoundEvent, float VolumeMultiplier = 1.0f);
};
