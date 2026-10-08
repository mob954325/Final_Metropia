/**
 * @class : 투사체 전역 세팅인 UMetropiaProjectileSettings 클래스. Base Class는 UDeveloperSettings
 * @authors : 이창진
 * @details : 에디터의 프로젝트 세팅 > Game > Metropia Projectile Settings 에서 수치를 조절한다
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaProjectileSettings.generated.h"

UCLASS(Config=Game, DefaultConfig)
class METROPIA_API UMetropiaProjectileSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 플레이어 원거리 무기(권총 등) 탄속에 곱해지는 전역 배율. 적 투사체에는 적용되지 않는다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Projectile", meta=(ClampMin="0.1", UIMin="0.1", UIMax="10.0"))
	float PlayerProjectileSpeedMultiplier = 1.0f;
};
