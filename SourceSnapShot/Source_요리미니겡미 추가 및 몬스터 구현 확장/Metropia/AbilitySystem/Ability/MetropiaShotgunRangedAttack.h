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
	virtual float GetCurrentSpreadAngle() const override;

	// 이 값이 채워져 있으면, 장착된 원거리 무기의 ItemId가 이 값과 일치할 때만 활성화 가능하다.
	// 비워두면(NAME_None) 기존 UMetropiaRangedAttack과 동일하게 아무 원거리 무기나 허용한다.
	// CanActivateAbility()가 호출될 때마다 그 순간의 실제 장착 상태를 다시 조회하므로,
	// 무기를 교체한 직후의 다음 발사 입력부터 바로 반영된다(캐싱 없음).
	UPROPERTY(EditDefaultsOnly, Category="Shotgun")
	FName RequiredWeaponItemId = NAME_None;

	// 부모(UMetropiaRangedAttack)의 선언이 public이므로 오버라이드도 동일하게 public을 유지한다.
	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	virtual bool ShouldFireOnlyOncePerActivation() const override { return false; }
	virtual void HandleProjectileSpawnNotify() override;
	virtual FRotator AdjustProjectileSpawnRotation(const FRotator& InRotation) override;

	// 장착 무기에 반동 Fragment가 없을 때 쓰는 폴백 반각(도)/조준 배율. 반동 누적/감쇠 관련 필드는 쓰지 않는다.
	UPROPERTY(EditDefaultsOnly, Category="Shotgun")
	float DefaultPelletSpreadAngle = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category="Shotgun")
	float DefaultAimingSpreadMultiplier = 0.5f;

	// 장착 무기에 반동 Fragment가 있으면 그 BaseSpreadAngle을, 없으면 DefaultPelletSpreadAngle을 돌려준다.
	float GetEffectivePelletSpreadAngle() const;

	// 장착 무기에 반동 Fragment가 있으면 그 AimingSpreadMultiplier를, 없으면 DefaultAimingSpreadMultiplier를 돌려준다.
	float GetEffectiveAimingSpreadMultiplier() const;
};
