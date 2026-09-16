#include "MetropiaSoundFunctionLibrary.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/Audio/MetropiaSoundSubsystem.h"

UMetropiaSoundSubsystem* UMetropiaSoundFunctionLibrary::GetMetropiaSoundSubsystem(const UObject* WorldContextObject)
{
	if (!IsValid(WorldContextObject))
	{
		return nullptr;
	}

	const UWorld* World = WorldContextObject->GetWorld();
	if (!IsValid(World))
	{
		return nullptr;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	if (!IsValid(GameInstance))
	{
		return nullptr;
	}

	return GameInstance->GetSubsystem<UMetropiaSoundSubsystem>();
}

void UMetropiaSoundFunctionLibrary::PlayBGM(const UObject* WorldContextObject, FName SoundId, float FadeInTime, float ExistingFadeOutTime)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->PlayBGM(SoundId, FadeInTime, ExistingFadeOutTime);
	}
}

void UMetropiaSoundFunctionLibrary::StopBGM(const UObject* WorldContextObject, float FadeOutTime)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->StopBGM(FadeOutTime);
	}
}

void UMetropiaSoundFunctionLibrary::PlayAMB(const UObject* WorldContextObject, FName SoundId, float FadeInTime, float ExistingFadeOutTime)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->PlayAMB(SoundId, FadeInTime, ExistingFadeOutTime);
	}
}

void UMetropiaSoundFunctionLibrary::StopAMB(const UObject* WorldContextObject, float FadeOutTime)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->StopAMB(FadeOutTime);
	}
}

void UMetropiaSoundFunctionLibrary::PlaySFX(const UObject* WorldContextObject, FName SoundId, FVector /*Location*/, float VolumeMultiplier)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->PlaySFX(SoundId, VolumeMultiplier);
	}
}

void UMetropiaSoundFunctionLibrary::PlaySFX2D(const UObject* WorldContextObject, FName SoundId, float VolumeMultiplier)
{
	PlaySFX(WorldContextObject, SoundId, FVector::ZeroVector, VolumeMultiplier);
}

void UMetropiaSoundFunctionLibrary::PlayUISound(const UObject* WorldContextObject, FName SoundId, float VolumeMultiplier)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->PlayUISound(SoundId, VolumeMultiplier);
	}
}

void UMetropiaSoundFunctionLibrary::PlaySystemSound(const UObject* WorldContextObject, FName SoundId, float VolumeMultiplier)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->PlaySystemSound(SoundId, VolumeMultiplier);
	}
}

void UMetropiaSoundFunctionLibrary::SetSFXReverbEnabled(const UObject* WorldContextObject, bool bEnabled)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->SetSFXReverbEnabled(bEnabled);
	}
}

bool UMetropiaSoundFunctionLibrary::IsSFXReverbEnabled(const UObject* WorldContextObject)
{
	if (const UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		return SoundSubsystem->IsSFXReverbEnabled();
	}

	return false;
}

void UMetropiaSoundFunctionLibrary::SetMasterVolume(const UObject* WorldContextObject, float InVolume)
{
	if (UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		SoundSubsystem->SetMasterVolume(InVolume);
	}
}

float UMetropiaSoundFunctionLibrary::GetMasterVolume(const UObject* WorldContextObject)
{
	if (const UMetropiaSoundSubsystem* SoundSubsystem = GetMetropiaSoundSubsystem(WorldContextObject))
	{
		return SoundSubsystem->GetMasterVolume();
	}

	return 1.0f;
}
