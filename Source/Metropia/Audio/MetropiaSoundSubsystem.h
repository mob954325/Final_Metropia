/*
* [260914] 카테고리 기반 SFX 리버브 및 월드 전환 수명 관리
*/
// @date 2026-09-14
#pragma once

#include "CoreMinimal.h"
#include "AudioDeviceHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaSoundTypes.h"
#include "MetropiaSoundSubsystem.generated.h"

class UAudioComponent;
class UMetropiaSoundDataAsset;
class USoundBase;
class USoundClass;
class USoundConcurrency;
class USoundMix;
class UReverbEffect;

/**
 * @brief 사운드 실행 및 조절 기능 함수가 포함되어있는 클래스
 * @author 이성호
 * @details MetropiaSoundSetting에서 사용하는 에셋을 초기화하여 언리얼의 사운드 기능을 사용할 수 있게하는 서브클래스.
 *			효과음, BGM, 환경음, 시스템, UI등의 사운드를 실행할 수 있고 음량을 조절할 수 있다.
 *			소리는 문자열로 호출한다.
 */
UCLASS()
class METROPIA_API UMetropiaSoundSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void SetSoundDataAsset(UMetropiaSoundDataAsset* InSoundDataAsset);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	bool GetSoundEntry(FName SoundId, FMetropiaSoundEntry& OutEntry) const;

	UFUNCTION(BlueprintPure, Category="Metropia|Sound")
	USoundBase* FindSound(FName SoundId) const;

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void PlayBGM(FName SoundId, float FadeInTime = 0.5f, float ExistingFadeOutTime = 0.5f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void StopBGM(float FadeOutTime = 0.5f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void PlayAMB(FName SoundId, float FadeInTime = 0.5f, float ExistingFadeOutTime = 0.5f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void StopAMB(float FadeOutTime = 0.5f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void PlaySFX(FName SoundId, float VolumeMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(DeprecatedFunction, DeprecationMessage="Use PlaySFX instead."))
	void PlaySFX2D(FName SoundId, float VolumeMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void PlayUISound(FName SoundId, float VolumeMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void PlaySystemSound(FName SoundId, float VolumeMultiplier = 1.0f);

	// 원음은 유지하고 SFX 잔향 출력만 설정된 시간 동안 보간한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Sound|Reverb")
	void SetSFXReverbEnabled(bool bEnabled);

	// 실제 보간 진행률이 아닌 마지막 요청 상태를 반환한다.
	UFUNCTION(BlueprintPure, Category="Metropia|Sound|Reverb")
	bool IsSFXReverbEnabled() const;

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void SetMasterVolume(float InVolume);

	UFUNCTION(BlueprintPure, Category="Metropia|Sound")
	float GetMasterVolume() const;

	// 카테고리에 적용된 채널(동시 재생) 수. 사운드 매니저 창에서 설정한 값이다.
	UFUNCTION(BlueprintPure, Category="Metropia|Sound|Channel")
	int32 GetChannelCount(EMetropiaSoundCategory Category) const;

private:
	void RebuildChannels();
	USoundConcurrency* FindChannel(EMetropiaSoundCategory Category) const;
	void InitializeReverbRouting();
	void ConfigureReverbRouting(UAudioComponent* AudioComponent, EMetropiaSoundCategory Category);
	void ApplySFXReverb(float FadeTime);
	void EnsureSFXReverbApplied();
	void ReleaseSFXReverb();
	void HandlePostLoadMap(UWorld* LoadedWorld);
	void HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);
	void RebuildSoundEntryMap();
	const FMetropiaSoundEntry* FindSoundEntryInternal(FName SoundId) const;
	bool CanPlaySound() const;
	void PlayManaged2D(FName SoundId, EMetropiaSoundCategory ExpectedCategory, TObjectPtr<UAudioComponent>& ManagedComponent, float& ManagedBaseVolume, float FadeInTime, float ExistingFadeOutTime);
	void StopManagedSound(TObjectPtr<UAudioComponent>& ManagedComponent, float FadeOutTime);
	void ScheduleAudioComponentDestroy(UAudioComponent* AudioComponent, float Delay);
	void PlayOneShot2D(FName SoundId, EMetropiaSoundCategory ExpectedCategory, float VolumeMultiplier);

	// Settings에서 지정한 사운드 데이터 에셋
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaSoundDataAsset> SoundDataAsset;

	// SoundID를 키로 매핑한 사운드 엔트리
	UPROPERTY(Transient)
	TMap<FName, FMetropiaSoundEntry> SoundEntryMap;

	// 카테고리별 채널. 같은 카테고리의 소리가 하나의 동시성 그룹을 공유한다.
	UPROPERTY(Transient)
	TMap<EMetropiaSoundCategory, TObjectPtr<USoundConcurrency>> ChannelMap;

	// 현재 BGM
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> CurrentBGMComponent;

	// 현재 환경음
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> CurrentAMBComponent;

	// settings에서 지정한 USoundMix
	UPROPERTY(Transient)
	TObjectPtr<USoundMix> MasterSoundMix;

	// settings에서 지정한 MasterSound 클래스
	UPROPERTY(Transient)
	TObjectPtr<USoundClass> MasterSoundClass;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> SFXReverbSoundClass;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> NonReverbSoundClass;

	UPROPERTY(Transient)
	TObjectPtr<UReverbEffect> SFXReverbEffect;

	FAudioDeviceHandle ReverbAudioDevice;
	TWeakObjectPtr<UWorld> ReverbWorld;
	FDelegateHandle PostLoadMapHandle;
	FDelegateHandle WorldCleanupHandle;
	
	// Reverb 설정 저장
	FName SFXReverbTag;
	bool bSFXReverbEnabled = false;
	float SFXReverbVolume = 0.5f;
	float SFXReverbFadeInTime = 1.0f;
	float SFXReverbFadeOutTime = 1.0f;
	float SFXReverbPriority = 1000.0f;

	float MasterVolume = 1.0f;
	float CurrentBGMBaseVolume = 1.0f;
	float CurrentAMBBaseVolume = 1.0f;
};