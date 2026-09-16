/*
* [260915] SFX 리버브 ON/OFF 및 상태 조회 호출 함수 추가
*/
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaSoundFunctionLibrary.generated.h"

/**
 * @brief 사운드 관련 플레이 함수가 모여있는 클래스 입니다.
 * @author 이성호
 * @details MetropiaSoundSubsystem을 찾아서 플레이 함수를 호출합니다.
 */
UCLASS()
class METROPIA_API UMetropiaSoundFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintPure, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static UMetropiaSoundSubsystem* GetMetropiaSoundSubsystem(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static void PlayBGM(const UObject* WorldContextObject, FName SoundId, float FadeInTime = 0.5f, float ExistingFadeOutTime = 0.5f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static void StopBGM(const UObject* WorldContextObject, float FadeOutTime = 0.5f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static void PlayAMB(const UObject* WorldContextObject, FName SoundId, float FadeInTime = 0.5f, float ExistingFadeOutTime = 0.5f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static void StopAMB(const UObject* WorldContextObject, float FadeOutTime = 0.5f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static void PlaySFX(const UObject* WorldContextObject, FName SoundId, FVector Location, float VolumeMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject", DeprecatedFunction, DeprecationMessage="Use PlaySFX instead."))
	static void PlaySFX2D(const UObject* WorldContextObject, FName SoundId, float VolumeMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static void PlayUISound(const UObject* WorldContextObject, FName SoundId, float VolumeMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static void PlaySystemSound(const UObject* WorldContextObject, FName SoundId, float VolumeMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound|Reverb", meta=(WorldContext="WorldContextObject"))
	static void SetSFXReverbEnabled(const UObject* WorldContextObject, bool bEnabled);

	// 실제 보간량이 아닌 마지막 ON/OFF 요청 상태를 반환한다.
	UFUNCTION(BlueprintPure, Category="Metropia|Sound|Reverb", meta=(WorldContext="WorldContextObject"))
	static bool IsSFXReverbEnabled(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static void SetMasterVolume(const UObject* WorldContextObject, float InVolume);

	UFUNCTION(BlueprintPure, Category="Metropia|Sound", meta=(WorldContext="WorldContextObject"))
	static float GetMasterVolume(const UObject* WorldContextObject);
};
