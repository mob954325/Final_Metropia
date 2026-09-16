#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaBloodDecalSettings.generated.h"

class UMaterialInterface;

/**
 * @brief 혈흔 바닥 데칼 세팅 클래스
 * @details 프로젝트 세팅에서 지정할 수 있는 혈흔 데칼 세팅용 클래스 (MetropiaNiagaraSettings와 동일한 패턴)
 */
UCLASS(Config=Game, DefaultConfig)
class METROPIA_API UMetropiaBloodDecalSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 바닥에 투사할 혈흔 데칼 머티리얼
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="BloodDecal")
	TSoftObjectPtr<UMaterialInterface> DecalMaterial;

	// 데칼 크기 (박스 익스텐트)
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="BloodDecal")
	FVector DecalSize = FVector(64.f, 64.f, 64.f);

	// 페이드 시작까지 대기 시간(초)
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="BloodDecal", meta=(ClampMin="0.0"))
	float FadeStartDelay = 8.f;

	// 페이드아웃 지속 시간(초)
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="BloodDecal", meta=(ClampMin="0.0"))
	float FadeOutDuration = 2.f;

	// 동시에 존재할 수 있는 최대 데칼 개수
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="BloodDecal", meta=(ClampMin="0"))
	int32 MaxConcurrentDecals = 30;
};
