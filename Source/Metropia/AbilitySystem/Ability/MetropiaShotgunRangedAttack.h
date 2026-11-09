/*
* [261102] 펠릿별 균등 구역과 구역 내 정규화 랜덤 오프셋 설정 추가
* @date 2026-11-02
*/
/*
* [261102] GA 고정 펠릿 퍼짐과 Fragment의 격발 조준 원점 반동 분리
* @date 2026-11-02
*/
/**
 * @class : 노티파이 1회당 여러 펠릿을 동시에 발사하는 산탄총류 원거리 공격 Ability
 * @details :
 * 		- MetropiaRangedAttack의 NumOfSpawnedProjectiles(기존 미사용 필드)를 재사용해,
 * 		  노티파이 1회당 그 개수만큼 투사체를 스폰하고 탄약은 1회만 소모한다.
 * 		- ShouldFireOnlyOncePerActivation()이 false라서, 몽타주 노티파이 개수만 다르게 하면
 * 		  같은 클래스로 기본 사격(노티파이 1개)과 특수 사격(노티파이 3개, 볼리 3연속)을 모두 처리한다.
 * 		- 탄퍼짐은 MetropiaSpreadRangedAttack과 달리 발사할수록 누적되지 않는 고정 반각 콘 랜덤이다.
 * 		- RequiredWeaponItemId가 채워져 있으면, 장착된 무기의 ItemId가 일치할 때만 활성화된다
 * 		  (같은 입력 태그를 공유하는 다른 원거리 어빌리티와 자동으로 구분하기 위함).
 * @date 2026-07-29
 */

#pragma once

#include "CoreMinimal.h"
#include "MetropiaRangedAttack.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "MetropiaShotgunRangedAttack.generated.h"

UCLASS()
class METROPIA_API UMetropiaShotgunRangedAttack : public UMetropiaRangedAttack
{
	GENERATED_BODY()

public:
	UMetropiaShotgunRangedAttack();

	virtual float GetCurrentSpreadAngle() const override;

	// RequiredWeaponItemId와 그 판정은 UMetropiaRangedAttack으로 올렸다. ( 260917 : KAN-477 )
	// 라이플 등 다른 무기별 사격 어빌리티도 같은 장치가 필요해졌기 때문이다.
	// 기존 GA_ShotgunRangedAttack의 값(wp_003)은 프로퍼티 이름이 같아 그대로 이어진다.

protected:
	// Each pellet rolls its integer body damage once when its params are created.
	// Critical multipliers are still applied at impact; no distance falloff.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Shotgun|Damage", meta=(ClampMin="0"))
	int32 MinPelletDamage = 38;

	// Keep the existing BP property as the maximum roll (default 40).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Shotgun|Damage", meta=(ClampMin="0"))
	float PelletDamage = 40.0f;

	virtual float GetResolvedDamage() const override
	{
		const int32 Maximum = FMath::Max(0, FMath::RoundToInt(PelletDamage));
		const int32 Minimum = FMath::Clamp(MinPelletDamage, 0, Maximum);
		return static_cast<float>(FMath::RandRange(Minimum, Maximum));
	}

	virtual bool ShouldFireOnlyOncePerActivation() const override { return false; }
	virtual void HandleProjectileSpawnNotify() override;
	virtual FRotator AdjustProjectileSpawnRotation(const FRotator& InRotation) override;

	// 고정 반각 안의 방향을 구한다. 격발 원점 반동과 펠릿 퍼짐이 각각 사용한다.
	static FVector MakeConeSpreadDirection(const FVector& BaseDirection, float HalfAngleDegrees);

	// 장착 무기에 반동 Fragment가 없을 때 쓰는 폴백 반각(도)/조준 배율. 반동 누적/감쇠 관련 필드는 쓰지 않는다.
	// [261102] 이제 Fragment와 독립적인 펠릿 고정 반각이다. 조준/누적 반동에도 변하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Shotgun", meta=(ClampMin="0", ClampMax="90", Units="Degrees", DisplayName="Pellet Spread Half Angle"))
	float DefaultPelletSpreadAngle = 5.0f;

	// 0: 자기 구역 중앙 고정, 1: 자기 구역 전체에서 랜덤. 구역 밖으로 벗어나지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Shotgun", meta=(ClampMin="0", ClampMax="1", UIMin="0", UIMax="1", DisplayName="Pellet Spread Random Offset", DisplayAfter="DefaultPelletSpreadAngle"))
	float PelletSpreadRandomOffset = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Shotgun")
	float DefaultAimingSpreadMultiplier = 0.5f;

	// 장착 무기에 반동 Fragment가 있으면 그 BaseSpreadAngle을, 없으면 DefaultPelletSpreadAngle을 돌려준다.
	float GetEffectivePelletSpreadAngle() const;

	// 장착 무기에 반동 Fragment가 있으면 그 AimingSpreadMultiplier를, 없으면 DefaultAimingSpreadMultiplier를 돌려준다.
	float GetEffectiveAimingSpreadMultiplier() const;

private:
	// 같은 격발의 펠릿들이 공유하는 로컬 조준 방향. 펠릿마다 다시 추첨하지 않는다.
	FVector ShotRecoilLocalDirection = FVector::ForwardVector;

	// 현재 생성 중인 펠릿에 할당된 수평 각도. 발사 루프에서 구역별로 결정한다.
	float CurrentPelletSpreadYaw = 0.0f;
};
