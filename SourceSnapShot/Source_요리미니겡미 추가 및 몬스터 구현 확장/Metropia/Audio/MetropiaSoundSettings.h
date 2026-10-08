#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaSoundSettings.generated.h"

class UMetropiaSoundDataAsset;
class USoundClass;
class USoundMix;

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
};
