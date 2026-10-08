/*
* [260702] 반동 탄 분산 계산이 포함된 원거리 공격 Ability 신규 작성 (MetropiaWeaponSpreadAbility 대체)
* @date 2026-07-02
*/

/**
 * @class : 발사할수록 탄 분산이 누적되는 원거리 공격 Ability
 * @details :
 * 		- MetropiaBurstFireRangedAttack과 같은 방식의 MetropiaRangedAttack 파생 구현이다.
 * 		- InstancedPerActor 인스턴스가 반동 상태를 소유하므로 활성화 사이에도 분산이 유지된다.
 * 		- 감쇠는 틱 없이 조회 시점에 경과 시간으로 계산한다.
 * 		- 오프셋 각은 분산 콘 반경의 [최소 비율 ~ 100%] 띠에서 뽑고,
 * 		  최소 비율은 분산도가 MaxSpreadAngle에 근접한 정도에 비례해 0 → MinSpreadRangeRatio로 커진다.
 * @author : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "MetropiaRangedAttack.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "MetropiaSpreadRangedAttack.generated.h"

UCLASS()
class METROPIA_API UMetropiaSpreadRangedAttack : public UMetropiaRangedAttack
{
	GENERATED_BODY()

public:
	UMetropiaSpreadRangedAttack();

	/**
	 *  @authors : 강성근
	 *	@brief : 현재 탄 분산 반각(도)을 돌려준다.
	 *	@details : 조회 시점에 마지막 반동 이후 경과 시간으로 감쇠를 계산하고, State.Aiming 중이면 배율을 적용한다.
	 */
	virtual float GetCurrentSpreadAngle() const override;

protected:
	// 발사 직전 회전에 분산을 적용하고 반동을 누적한다.
	virtual FRotator AdjustProjectileSpawnRotation(const FRotator& InRotation) override;

	virtual float GetAttackMontagePlayRate() const override;

	UPROPERTY(EditDefaultsOnly, Category="Ranged", meta=(ClampMin="0.01"))
	float DefaultAttackMontagePlayRate = 1.0f;

	// 장착 무기에 반동 Fragment가 없을 때 쓰는 폴백 값
	UPROPERTY(EditDefaultsOnly, Category="Weapon Spread")
	FInv_WeaponRecoilFragment DefaultRecoil;

private:
	// 장착 무기의 반동 Fragment가 있으면 그 값을, 없으면 DefaultRecoil을 돌려준다.
	const FInv_WeaponRecoilFragment& GetEffectiveRecoil() const;

	// 기준 방향에 현재 분산을 적용한 발사 방향을 만든다.
	FVector MakeSpreadShotDirection(const FVector& BaseDirection) const;

	// 발사 1회분 반동을 누적한다.
	void AddRecoil(float Magnitude);

	// 감쇠만 반영한 분산각. 조준 배율은 적용하지 않는다.
	float GetDecayedSpreadAngle() const;

	float SpreadAngleAtLastRecoil = 0.0f;
	double LastRecoilTime = 0.0;
};
