#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MetropiaSoundTypes.generated.h"

class USoundBase;

/**
 * @brief 사운드 분류 enum
 * @author 이성호
 */
UENUM(BlueprintType)
enum class EMetropiaSoundCategory : uint8
{
	BGM,
	SFX,
	UI,
	AMB,
	System
};

/**
 * @brief 사운드 데이터 구조체
 * @author 이성호
 */
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaSoundEntry
{
	GENERATED_BODY()

	// 사운드 아이디
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName SoundId = NAME_None;

	// 사운드 분류
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	EMetropiaSoundCategory Category = EMetropiaSoundCategory::SFX;

	// 실제 사운드 에셋
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<USoundBase> Sound = nullptr;

	// 소리 계수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="0.0"))
	float VolumeMultiplier = 1.0f;

	// 피치 계수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="0.0"))
	float PitchMultiplier = 1.0f;

	// SFX 재생 시 함께 스폰할 나이아가라 태그 (SFX 카테고리 전용, 선택 사항)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag LinkedNiagaraTag = FGameplayTag();
};
