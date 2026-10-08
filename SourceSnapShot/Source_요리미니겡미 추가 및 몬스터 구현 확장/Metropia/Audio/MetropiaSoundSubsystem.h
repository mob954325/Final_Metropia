#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaSoundTypes.h"
#include "MetropiaSoundSubsystem.generated.h"

class UAudioComponent;
class UMetropiaSoundDataAsset;
class USoundBase;
class USoundClass;
class USoundMix;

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

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound")
	void SetMasterVolume(float InVolume);

	UFUNCTION(BlueprintPure, Category="Metropia|Sound")
	float GetMasterVolume() const;

private:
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

	float MasterVolume = 1.0f;
	float CurrentBGMBaseVolume = 1.0f;
	float CurrentAMBBaseVolume = 1.0f;
};
