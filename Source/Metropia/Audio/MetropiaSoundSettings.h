/*
* [260914] SFX 리버브 효과와 보간 설정 추가
*/
// @date 2026-09-14
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaSoundSettings.generated.h"

class UMetropiaSoundDataAsset;
class USoundClass;
class USoundMix;
class UReverbEffect;

/**
 * @brief 게임 사운드 세팅 클래스
 * @author 이성호
 * @details 프로젝트 세팅에서 지정할 수 있는 사운드 세팅용 클래스
 */
UCLASS(Config=Game, DefaultConfig)
class METROPIA_API UMetropiaSoundSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 게임에서 사용할 사운드 데이터 모음
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Sound")
	TSoftObjectPtr<UMetropiaSoundDataAsset> DefaultSoundDataAsset;

	// 볼륨, 피치등 효과 값을 덮어 쓴다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Volume")
	TSoftObjectPtr<USoundMix> MasterSoundMix;

	// 사운드를 그룹화하고 파라미터를 조절하기 위한 클래스
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Volume")
	TSoftObjectPtr<USoundClass> MasterSoundClass;

	// 미지정 시 기본 잔향 효과를 런타임에 생성한다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Reverb")
	TSoftObjectPtr<UReverbEffect> SFXReverbEffect;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SFXReverbVolume = 0.5f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Reverb", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SFXReverbSendAmount = 0.5f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Reverb", meta=(ClampMin="0.0"))
	float SFXReverbFadeInTime = 1.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Reverb", meta=(ClampMin="0.0"))
	float SFXReverbFadeOutTime = 1.0f;

	// 이 기능으로 관리하는 환경에서는 AudioVolume의 Priority보다 높게 지정한다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Reverb")
	float SFXReverbPriority = 1000.0f;
};
