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
	/**
	 * 플레이어 원거리 무기(권총 등) 탄속에 곱해지는 전역 배율. 적 투사체에는 적용되지 않는다.
	 *
	 * [260911] 이 값을 올리면 탄이 총구에서 한참 앞에서부터 보이기 시작한다.
	 * 투사체는 한 프레임에 (탄속 / 프레임레이트)만큼 순간이동하듯 건너뛰는데,
	 * 트레일 이펙트는 탄보다 한두 프레임 뒤까지만 그려지기 때문이다.
	 * 기본 탄속 3000cm/s, 렌더 54fps 기준으로 한 프레임 이동 거리는 다음과 같다.
	 *
	 *     배율 1.0 -> 3000cm/s ->  56cm/프레임   (총구 바로 앞에서 보인다)
	 *     배율 2.0 -> 6000cm/s -> 111cm/프레임
	 *     배율 3.0 -> 9000cm/s -> 167cm/프레임   (첫 렌더 프레임부터 1.7m 앞)
	 *
	 * 탄을 더 빠르게 하고 싶으면 배율만 올리지 말고 트레일(P_Trail_Classic_02)의
	 * 파티클 수명도 같이 늘려야 한다. 그래야 총구부터 탄까지가 이어져 보인다.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Projectile", meta=(ClampMin="0.1", UIMin="0.1", UIMax="10.0"))
	float PlayerProjectileSpeedMultiplier = 1.0f;
};
