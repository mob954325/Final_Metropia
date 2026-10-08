/**
 * @class : GE_Damage의 최종 데미지 계산식(BaseDamage x CriticalMultiplier)을 담당하는 ExecutionCalculation
 * @authors : 이창진
 */

#include "MetropiaDamageExecCalculation.h"

#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaDamageExecCalculation::UMetropiaDamageExecCalculation()
{
}

/**
 * @brief : GE_Damage의 IncomingDamage 모디파이어가 이 클래스를 통해 최종 데미지를 계산합니다
 * @details :
 * 		1. BaseDamage는 Ability가 주입한 SetByCaller 태그(예: Damage.Physical)에서 가져옵니다
 * 		2. CriticalMultiplier는 Damage.CriticalMultiplier 태그에서 가져오고, 없으면 1.0(비치명타)으로 취급합니다
 * 		3. 최종 데미지 = BaseDamage x CriticalMultiplier를 IncomingDamage에 더합니다
 * 		기획자가 배율/공식을 바꾸고 싶으면 이 함수만 수정하면 됩니다
 */
void UMetropiaDamageExecCalculation::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	const FGameplayTag& CriticalMultiplierTag = FMetropiaGameplayTags::Get().Damage_CriticalMultiplier;

	float BaseDamage = 0.f;
	for (const TPair<FGameplayTag, float>& SetByCallerPair : Spec.SetByCallerTagMagnitudes)
	{
		if (SetByCallerPair.Key != CriticalMultiplierTag)
		{
			BaseDamage += SetByCallerPair.Value;
		}
	}

	const float CriticalMultiplier = Spec.GetSetByCallerMagnitude(CriticalMultiplierTag, false, 1.f);
	const float FinalDamage = BaseDamage * CriticalMultiplier;

	OutExecutionOutput.AddOutputModifier(
		FGameplayModifierEvaluatedData(UMetropiaAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, FinalDamage));
}
