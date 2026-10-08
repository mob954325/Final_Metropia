/**
 * @class : Ability에서 데미지를 관리하는 UMetropiaDamageGameplayAbility 클래스
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "MetropiaGameplayAbility.h"
#include "Metropia/MetropiaAbilityTypes.h"
#include "MetropiaDamageGameplayAbility.generated.h"

class UDataTable;

UCLASS()
class METROPIA_API UMetropiaDamageGameplayAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()
public:
	UMetropiaDamageGameplayAbility();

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Damage")
	TObjectPtr<UDataTable> ItemCatalogDataTable;

	/**
	 * 그냥 float이 아니라 FScalableFloat을 쓰는 이유
	 *	- float은 값이 고정됩니다
	 *	- FScalableFloat은 DataTable 연동으로 레벨에 따라 데미지를 다르게 변하도록 해줍니다
	 *	- 즉 데이터 숫자 변경으로 레벨에 따른 데미지 증가, 감소를 쉽게 만들기 위함입니다
	 */
	UPROPERTY(EditDefaultsOnly, Category="Damage")
	FScalableFloat Damage;

	float GetResolvedDamage() const;

	UDataTable* GetItemCatalogDataTable() const;
};
