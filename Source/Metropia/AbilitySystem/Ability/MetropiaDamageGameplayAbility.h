/**
 * @class : Ability에서 데미지를 관리하는 UMetropiaDamageGameplayAbility 클래스
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "MetropiaGameplayAbility.h"
#include "Metropia/MetropiaAbilityTypes.h"
#include "MetropiaDamageGameplayAbility.generated.h"

UCLASS()
class METROPIA_API UMetropiaDamageGameplayAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable)
	void CallDamage(AActor* TargetActor);

	UFUNCTION(BlueprintPure)
	FDamageEffectParams MakeDamageEffectParamsFromClassDefaults(
		AActor* TargetActor = nullptr,
		bool bOverridePitch = false,
		float PitchOverride = 0.f) const;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, Category="Damage")
	FGameplayTag DamageTag;

	/**
	 * 그냥 float이 아니라 FScalableFloat을 쓰는 이유
	 *	- float은 값이 고정됩니다
	 *	- FScalableFloat은 DataTable 연동으로 레벨에 따라 데미지를 다르게 변하도록 해줍니다
	 *	- 즉 데이터 숫자 변경으로 레벨에 따른 데미지 증가, 감소를 쉽게 만들기 위함입니다
	 */
	UPROPERTY(EditDefaultsOnly, Category="Damage")
	FScalableFloat Damage;

	/**
	 * true면 장착한 원거리 무기의 AttackPower(DT_ItemCatalog)가 Damage 대신 쓰인다. 총 공격처럼 무기를 따라가야 하는 어빌리티용.
	 * 스킬처럼 무기와 상관없이 자기 Damage만 써야 하는 어빌리티는 false로 둔다.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Damage")
	bool bUseEquippedWeaponAttackPower = true;

	virtual float GetResolvedDamage() const;

	// 무기를 따르지 않는 어빌리티(bUseEquippedWeaponAttackPower=false)로 처치했을 때의 사망 넉백 세기.
	// 0이면 몬스터 BP의 KnockBackPower를 쓴다. ( 260929 : KAN-799 )
	UPROPERTY(EditDefaultsOnly, Category="Damage|KnockBack", meta=(ClampMin="0"))
	float SkillKnockBackPower = 0.f;

	// 이 어빌리티가 직접 때린 적을 공중으로 띄울지. 수류탄처럼 터지는 스킬만 켠다. ( 260929 : KAN-799 )
	UPROPERTY(EditDefaultsOnly, Category="Damage|KnockBack")
	FMetropiaAirKnockBack AirKnockBack;

public:
	// 사망 넉백 세기. 무기를 따르는 어빌리티는 장착 무기의 KnockBackPower(DT_ItemCatalog),
	// 아니면 SkillKnockBackPower. 0이면 몬스터 기본값을 쓰라는 뜻이다. ( 260929 : KAN-799 )
	float GetResolvedKnockBackPower() const;

	const FMetropiaAirKnockBack& GetAirKnockBack() const { return AirKnockBack; }
};
