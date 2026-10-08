/**
 * @class : GE_Damage의 최종 데미지 계산식(BaseDamage x CriticalMultiplier)을 담당하는 ExecutionCalculation
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "MetropiaDamageExecCalculation.generated.h"

UCLASS()
class METROPIA_API UMetropiaDamageExecCalculation : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UMetropiaDamageExecCalculation();

	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
