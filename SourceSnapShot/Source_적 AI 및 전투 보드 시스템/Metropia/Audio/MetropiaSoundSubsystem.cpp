#include "MetropiaSoundSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MetropiaSoundDataAsset.h"
#include "MetropiaSoundSettings.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "TimerManager.h"

/**
 * @note TAG : 사운드 에셋 초기화 지점 
 */
void UMetropiaSoundSubsystem::Initialize(FSubsystemCollectionBase& Collection) // 게임 실행 시 호출된다.
{
	Super::Initialize(Collection);

	const UMetropiaSoundSettings* Settings = GetDefault<UMetropiaSoundSettings>();
	if (IsValid(Settings))
	{
		SetSoundDataAsset(Settings->DefaultSoundDataAsset.LoadSynchronous());
		MasterSoundMix = Settings->MasterSoundMix.LoadSynchronous();
		MasterSoundClass = Settings->MasterSoundClass.LoadSynchronous();
	}
}

void UMetropiaSoundSubsystem::Deinitialize()
{
	StopBGM(0.0f);
	StopAMB(0.0f);
	SoundEntryMap.Empty();
	SoundDataAsset = nullptr;
	MasterSoundMix = nullptr;
	MasterSoundClass = nullptr;

	Super::Deinitialize();
}

void UMetropiaSoundSubsystem::SetSoundDataAsset(UMetropiaSoundDataAsset* InSoundDataAsset)
{
	SoundDataAsset = InSoundDataAsset;
	RebuildSoundEntryMap();
}

void UMetropiaSoundSubsystem::RebuildSoundEntryMap()
{
	SoundEntryMap.Empty();

	if (!IsValid(SoundDataAsset))
	{
		return;
	}

	for (const FMetropiaSoundEntry& Entry : SoundDataAsset->SoundEntries)
	{
		if (Entry.SoundId.IsNone() || !IsValid(Entry.Sound))
		{
			continue;
		}

		SoundEntryMap.Add(Entry.SoundId, Entry);
	}
}

const FMetropiaSoundEntry* UMetropiaSoundSubsystem::FindSoundEntryInternal(FName SoundId) const
{
	if (SoundId.IsNone())
	{
		return nullptr;
	}

	return SoundEntryMap.Find(SoundId);
}

bool UMetropiaSoundSubsystem::GetSoundEntry(FName SoundId, FMetropiaSoundEntry& OutEntry) const
{
	if (const FMetropiaSoundEntry* Entry = FindSoundEntryInternal(SoundId))
	{
		OutEntry = *Entry;
		return true;
	}

	return false;
}

USoundBase* UMetropiaSoundSubsystem::FindSound(FName SoundId) const
{
	if (const FMetropiaSoundEntry* Entry = FindSoundEntryInternal(SoundId))
	{
		return Entry->Sound;
	}

	return nullptr;
}

void UMetropiaSoundSubsystem::StopManagedSound(TObjectPtr<UAudioComponent>& ManagedComponent, float FadeOutTime)
{
	UAudioComponent* ComponentToStop = ManagedComponent.Get();
	ManagedComponent = nullptr;

	if (!IsValid(ComponentToStop))
	{
		return;
	}

	if (FadeOutTime > 0.0f)
	{
		ComponentToStop->FadeOut(FadeOutTime, 0.0f);
		ScheduleAudioComponentDestroy(ComponentToStop, FadeOutTime + 0.05f);
	}
	else
	{
		ComponentToStop->Stop();
		ComponentToStop->DestroyComponent();
	}
}

void UMetropiaSoundSubsystem::ScheduleAudioComponentDestroy(UAudioComponent* AudioComponent, float Delay)
{
	if (!IsValid(AudioComponent))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World) || Delay <= 0.0f)
	{
		AudioComponent->Stop();
		AudioComponent->DestroyComponent();
		return;
	}

	TWeakObjectPtr<UAudioComponent> WeakAudioComponent = AudioComponent;
	FTimerDelegate CleanupDelegate = FTimerDelegate::CreateWeakLambda(this, [WeakAudioComponent]()
	{
		if (UAudioComponent* Component = WeakAudioComponent.Get())
		{
			Component->Stop();
			Component->DestroyComponent();
		}
	});

	FTimerHandle CleanupTimerHandle;
	World->GetTimerManager().SetTimer(CleanupTimerHandle, CleanupDelegate, Delay, false);
}

void UMetropiaSoundSubsystem::StopBGM(float FadeOutTime)
{
	StopManagedSound(CurrentBGMComponent, FadeOutTime);
}

void UMetropiaSoundSubsystem::StopAMB(float FadeOutTime)
{
	StopManagedSound(CurrentAMBComponent, FadeOutTime);
}

void UMetropiaSoundSubsystem::PlayManaged2D(
	FName SoundId,
	EMetropiaSoundCategory ExpectedCategory,
	TObjectPtr<UAudioComponent>& ManagedComponent,
	float& ManagedBaseVolume,
	float FadeInTime,
	float ExistingFadeOutTime
)
{
	if (!CanPlaySound())
	{
		return;
	}

	const FMetropiaSoundEntry* Entry = FindSoundEntryInternal(SoundId);
	if (!Entry || !IsValid(Entry->Sound))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaSoundSubsystem::PlayManaged2D missing sound: %s"), *SoundId.ToString());
		return;
	}

	if (Entry->Category != ExpectedCategory)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaSoundSubsystem::PlayManaged2D category mismatch: %s"), *SoundId.ToString());
		return;
	}

	StopManagedSound(ManagedComponent, ExistingFadeOutTime);
	ManagedBaseVolume = Entry->VolumeMultiplier;
	const float TargetVolume = ManagedBaseVolume * MasterVolume;

	ManagedComponent = UGameplayStatics::CreateSound2D(
		this,
		Entry->Sound,
		TargetVolume,
		Entry->PitchMultiplier,
		0.0f,
		nullptr,
		true,
		false
	);

	if (IsValid(ManagedComponent) && FadeInTime > 0.0f)
	{
		ManagedComponent->FadeIn(FadeInTime, TargetVolume);
	}
	else if (IsValid(ManagedComponent))
	{
		ManagedComponent->Play();
	}
}

void UMetropiaSoundSubsystem::PlayBGM(FName SoundId, float FadeInTime, float ExistingFadeOutTime)
{
	PlayManaged2D(SoundId, EMetropiaSoundCategory::BGM, CurrentBGMComponent, CurrentBGMBaseVolume, FadeInTime, ExistingFadeOutTime);
}

void UMetropiaSoundSubsystem::PlayAMB(FName SoundId, float FadeInTime, float ExistingFadeOutTime)
{
	PlayManaged2D(SoundId, EMetropiaSoundCategory::AMB, CurrentAMBComponent, CurrentAMBBaseVolume, FadeInTime, ExistingFadeOutTime);
}

void UMetropiaSoundSubsystem::PlayOneShot2D(
	FName SoundId,
	EMetropiaSoundCategory ExpectedCategory,
	float VolumeMultiplier
)
{
	if (!CanPlaySound())
	{
		return;
	}

	const FMetropiaSoundEntry* Entry = FindSoundEntryInternal(SoundId);
	if (!Entry || !IsValid(Entry->Sound))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaSoundSubsystem::PlayOneShot2D missing sound: %s"), *SoundId.ToString());
		return;
	}

	if (Entry->Category != ExpectedCategory)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaSoundSubsystem::PlayOneShot2D category mismatch: %s"), *SoundId.ToString());
		return;
	}

	UGameplayStatics::PlaySound2D(
		this,
		Entry->Sound,
		Entry->VolumeMultiplier * VolumeMultiplier * MasterVolume,
		Entry->PitchMultiplier
	);
}

void UMetropiaSoundSubsystem::PlaySFX(FName SoundId, float VolumeMultiplier)
{
	PlayOneShot2D(SoundId, EMetropiaSoundCategory::SFX, VolumeMultiplier);
}

void UMetropiaSoundSubsystem::PlaySFX2D(FName SoundId, float VolumeMultiplier)
{
	PlaySFX(SoundId, VolumeMultiplier);
}

void UMetropiaSoundSubsystem::PlayUISound(FName SoundId, float VolumeMultiplier)
{
	PlayOneShot2D(SoundId, EMetropiaSoundCategory::UI, VolumeMultiplier);
}

void UMetropiaSoundSubsystem::PlaySystemSound(FName SoundId, float VolumeMultiplier)
{
	PlayOneShot2D(SoundId, EMetropiaSoundCategory::System, VolumeMultiplier);
}

void UMetropiaSoundSubsystem::SetMasterVolume(float InVolume)
{
	MasterVolume = FMath::Clamp(InVolume, 0.0f, 1.0f);

	if (CanPlaySound() && IsValid(MasterSoundMix) && IsValid(MasterSoundClass))
	{
		UGameplayStatics::PushSoundMixModifier(this, MasterSoundMix);
		UGameplayStatics::SetSoundMixClassOverride(
			this,
			MasterSoundMix,
			MasterSoundClass,
			MasterVolume,
			1.0f,
			0.0f,
			true
		);
	}

	if (IsValid(CurrentBGMComponent))
	{
		CurrentBGMComponent->SetVolumeMultiplier(CurrentBGMBaseVolume * MasterVolume);
	}

	if (IsValid(CurrentAMBComponent))
	{
		CurrentAMBComponent->SetVolumeMultiplier(CurrentAMBBaseVolume * MasterVolume);
	}
}

float UMetropiaSoundSubsystem::GetMasterVolume() const
{
	return MasterVolume;
}

bool UMetropiaSoundSubsystem::CanPlaySound() const
{
	const UWorld* World = GetWorld();
	return IsValid(World) && World->GetNetMode() != NM_DedicatedServer;
}
