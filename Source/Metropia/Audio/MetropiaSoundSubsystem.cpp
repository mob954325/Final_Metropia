/*
* [260914] SFX 전용 Master Reverb 전송 및 ON/OFF 보간 구현
* [260922] 맵 로드 후 저장된 마스터 볼륨을 사운드 믹스에 재적용
* [260923] 음소거 중에도 BGM 재생을 유지하여 해제 시 소리가 돌아오도록 수정
* [261003] 카테고리별 채널(동시성 그룹)을 만들어 동시 재생 수를 제한
* [261007] BGM SoundWave 재생 시 반복을 활성화하여 곡 종료 후 재생 유지
*/
// @date 2026-09-14
// @date 2026-09-22
// @date 2026-09-23
// @date 2026-10-03
// @date 2026-10-07
#include "MetropiaSoundSubsystem.h"

#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "AudioThread.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MetropiaSoundDataAsset.h"
#include "MetropiaSoundSettings.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundWave.h"
#include "Sound/ReverbEffect.h"
#include "TimerManager.h"
#include "UObject/UObjectGlobals.h"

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

	InitializeReverbRouting();
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandlePostLoadMap);
	WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(this, &ThisClass::HandleWorldCleanup);
	EnsureSFXReverbApplied();
}

void UMetropiaSoundSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
	ReleaseSFXReverb();
	StopBGM(0.0f);
	StopAMB(0.0f);
	{
		FAudioThreadSuspendContext SuspendAudio;
		for (USoundClass* SoundClass : {SFXReverbSoundClass.Get(), NonReverbSoundClass.Get()})
		{
			if (IsValid(SoundClass) && IsValid(SoundClass->ParentClass))
			{
				SoundClass->ParentClass->ChildClasses.Remove(SoundClass);
				SoundClass->ParentClass = nullptr;
			}
		}
	}
	SFXReverbSoundClass = nullptr;
	NonReverbSoundClass = nullptr;
	SFXReverbEffect = nullptr;
	bSFXReverbEnabled = false;
	SoundEntryMap.Empty();
	ChannelMap.Empty();
	SoundDataAsset = nullptr;
	MasterSoundMix = nullptr;
	MasterSoundClass = nullptr;

	Super::Deinitialize();
}

void UMetropiaSoundSubsystem::InitializeReverbRouting()
{
	const UMetropiaSoundSettings* Settings = GetDefault<UMetropiaSoundSettings>();
	SFXReverbVolume = FMath::Clamp(Settings->SFXReverbVolume, 0.0f, 1.0f);
	SFXReverbFadeInTime = FMath::Max(Settings->SFXReverbFadeInTime, 0.0f);
	SFXReverbFadeOutTime = FMath::Max(Settings->SFXReverbFadeOutTime, 0.0f);
	SFXReverbPriority = Settings->SFXReverbPriority;
	SFXReverbTag = FName(*FString::Printf(TEXT("Metropia.SFXReverb.%u"), GetUniqueID()));
	SFXReverbEffect = Settings->SFXReverbEffect.LoadSynchronous();
	if (!IsValid(SFXReverbEffect))
	{
		SFXReverbEffect = NewObject<UReverbEffect>(this, NAME_None, RF_Transient);
		SFXReverbEffect->DecayTime = 2.5f;
	}

	
	// 오디오 디바이스에 리버브사운드클래스 등록
	FAudioThreadSuspendContext SuspendAudio;
	SFXReverbSoundClass = NewObject<USoundClass>(this, TEXT("SFXReverbRouting"), RF_Transient);
	NonReverbSoundClass = NewObject<USoundClass>(this, TEXT("NonReverbRouting"), RF_Transient);
	
	FAudioDeviceHandle AudioDevice = GetWorld()->GetAudioDevice();

	AudioDevice->RegisterSoundClass(SFXReverbSoundClass);
	AudioDevice->RegisterSoundClass(NonReverbSoundClass);

	// 두 등록 명령이 오디오 스레드에서 처리될 때까지 대기
	FAudioCommandFence Fence;
	Fence.BeginFence();
	Fence.Wait(); 

	// 원본 에셋의 리버브 값을 수정하지 않고, 마스터 음량 계층만 공유한다.
	for (USoundClass* SoundClass : {SFXReverbSoundClass.Get(), NonReverbSoundClass.Get()})
	{
		if (IsValid(MasterSoundClass))
		{
			SoundClass->Properties = MasterSoundClass->Properties;
			SoundClass->Properties.Volume = 1.0f;
			SoundClass->Properties.Pitch = 1.0f;
			SoundClass->ParentClass = MasterSoundClass;
			MasterSoundClass->ChildClasses.AddUnique(SoundClass);
		}
		const bool bSendReverb = SoundClass == SFXReverbSoundClass;
		SoundClass->Properties.bReverb = bSendReverb;
		SoundClass->Properties.Default2DReverbSendAmount = bSendReverb
			? FMath::Clamp(Settings->SFXReverbSendAmount, 0.0f, 1.0f) : 0.0f;
	}
}

void UMetropiaSoundSubsystem::ConfigureReverbRouting(UAudioComponent* AudioComponent, EMetropiaSoundCategory Category)
{
	if (IsValid(AudioComponent))
	{
		AudioComponent->SoundClassOverride = Category == EMetropiaSoundCategory::SFX
			? SFXReverbSoundClass : NonReverbSoundClass;
	}
}

void UMetropiaSoundSubsystem::SetSFXReverbEnabled(bool bEnabled)
{
	if (bSFXReverbEnabled == bEnabled)
	{
		EnsureSFXReverbApplied();
		return;
	}
	bSFXReverbEnabled = bEnabled;
	ApplySFXReverb(bEnabled ? SFXReverbFadeInTime : SFXReverbFadeOutTime);
}

bool UMetropiaSoundSubsystem::IsSFXReverbEnabled() const
{
	return bSFXReverbEnabled;
}

void UMetropiaSoundSubsystem::ApplySFXReverb(float FadeTime)
{
	UWorld* World = GetWorld();
	if (!CanPlaySound() || !World->bAllowAudioPlayback || !GEngine || !GEngine->UseSound() || !IsValid(SFXReverbEffect))
	{
		return;
	}
	FAudioDeviceHandle AudioDevice = World->GetAudioDevice();
	if (!AudioDevice.IsValid())
	{
		return;
	}
	if (ReverbAudioDevice.IsValid() && ReverbAudioDevice.GetDeviceID() != AudioDevice.GetDeviceID())
	{
		ReleaseSFXReverb();
	}
	ReverbAudioDevice = AudioDevice;
	ReverbWorld = World;
	AudioDevice->RegisterSoundClass(SFXReverbSoundClass);
	AudioDevice->RegisterSoundClass(NonReverbSoundClass);
	// OFF에서도 태그를 유지하여 다른 리버브 설정으로 복귀하지 않는다.
	UGameplayStatics::ActivateReverbEffect(this, SFXReverbEffect, SFXReverbTag,
		SFXReverbPriority, bSFXReverbEnabled ? SFXReverbVolume : 0.0f, FadeTime);
}

void UMetropiaSoundSubsystem::EnsureSFXReverbApplied()
{
	const UWorld* World = GetWorld();
	if (World && (!ReverbAudioDevice.IsValid() || ReverbWorld.Get() != World
		|| ReverbAudioDevice.GetDeviceID() != World->GetAudioDevice().GetDeviceID()))
	{
		ApplySFXReverb(0.0f);
	}
}

void UMetropiaSoundSubsystem::ReleaseSFXReverb()
{
	// 월드가 먼저 정리된 경우에도 등록했던 오디오 디바이스에서 해제한다.
	if (ReverbAudioDevice.IsValid())
	{
		ReverbAudioDevice->DeactivateReverbEffect(SFXReverbTag);
	}
	ReverbAudioDevice.Reset();
	ReverbWorld.Reset();
}

void UMetropiaSoundSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (LoadedWorld && LoadedWorld->GetGameInstance() == GetGameInstance())
	{
		EnsureSFXReverbApplied();

		// Initialize 시점에는 World가 없어 사운드 믹스를 적용할 수 없다.
		// 맵이 올라온 뒤 저장된 마스터 볼륨을 다시 적용해야 실제 음량에 반영된다.
		SetMasterVolume(MasterVolume);
	}
}

void UMetropiaSoundSubsystem::HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
	if (ReverbWorld.Get() == World)
	{
		ReleaseSFXReverb();
	}
}

void UMetropiaSoundSubsystem::SetSoundDataAsset(UMetropiaSoundDataAsset* InSoundDataAsset)
{
	SoundDataAsset = InSoundDataAsset;
	RebuildSoundEntryMap();
	RebuildChannels();
}

void UMetropiaSoundSubsystem::RebuildChannels()
{
	static constexpr EMetropiaSoundCategory Categories[] = {
		EMetropiaSoundCategory::BGM,
		EMetropiaSoundCategory::SFX,
		EMetropiaSoundCategory::UI,
		EMetropiaSoundCategory::AMB,
		EMetropiaSoundCategory::System
	};

	for (const EMetropiaSoundCategory Category : Categories)
	{
		TObjectPtr<USoundConcurrency>& Channel = ChannelMap.FindOrAdd(Category);
		if (!IsValid(Channel))
		{
			Channel = NewObject<USoundConcurrency>(this, NAME_None, RF_Transient);
		}

		const int32 ChannelCount = IsValid(SoundDataAsset)
			? SoundDataAsset->GetChannelCount(Category)
			: UMetropiaSoundDataAsset::GetDefaultChannelCount(Category);

		FSoundConcurrencySettings& Settings = Channel->Concurrency;
		Settings.SetMaxCount(ChannelCount);
		// 채널이 가득 차면 가장 오래된 소리를 끊고 새 소리를 우선한다.
		Settings.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
		// 끊길 때 짧게 페이드시켜 클릭 노이즈를 막는다.
		Settings.VoiceStealReleaseTime = 0.05f;
	}
}

USoundConcurrency* UMetropiaSoundSubsystem::FindChannel(EMetropiaSoundCategory Category) const
{
	const TObjectPtr<USoundConcurrency>* Channel = ChannelMap.Find(Category);
	return Channel ? Channel->Get() : nullptr;
}

int32 UMetropiaSoundSubsystem::GetChannelCount(EMetropiaSoundCategory Category) const
{
	const USoundConcurrency* Channel = FindChannel(Category);
	return IsValid(Channel) ? Channel->Concurrency.GetMaxCount() : UMetropiaSoundDataAsset::GetDefaultChannelCount(Category);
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

	if (ExpectedCategory == EMetropiaSoundCategory::BGM)
	{
		// SoundWave를 직접 재생할 때는 에셋의 반복 설정이 필요하다.
		if (USoundWave* SoundWave = Cast<USoundWave>(Entry->Sound.Get()))
		{
			SoundWave->bLooping = true;
		}

		// 마스터 볼륨이 0이어도 재생 위치를 유지해야 음소거 해제 후 BGM이 이어진다.
		Entry->Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	}

	StopManagedSound(ManagedComponent, ExistingFadeOutTime);
	EnsureSFXReverbApplied();
	ManagedBaseVolume = Entry->VolumeMultiplier;
	const float TargetVolume = ManagedBaseVolume * MasterVolume;

	ManagedComponent = UGameplayStatics::CreateSound2D(
		this,
		Entry->Sound,
		TargetVolume,
		Entry->PitchMultiplier,
		0.0f,
		FindChannel(Entry->Category),
		true,
		false
	);

	ConfigureReverbRouting(ManagedComponent, Entry->Category);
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
	
	EnsureSFXReverbApplied();
	UAudioComponent* AudioComponent = UGameplayStatics::CreateSound2D(
		this,
		Entry->Sound,
		Entry->VolumeMultiplier * VolumeMultiplier * MasterVolume,
		Entry->PitchMultiplier,
		0.0f,
		FindChannel(Entry->Category),
		false,
		true
	);
	ConfigureReverbRouting(AudioComponent, Entry->Category);
	if (IsValid(AudioComponent))
	{
		AudioComponent->Play();
	}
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
