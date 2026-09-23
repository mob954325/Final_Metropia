#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyMeleeAttack.h"
#include "MetropiaEnemySlowMeleeAttack.generated.h"

/**
 * @brief 플레이어 이동속도 감소 공격을 하는 어빌리티
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaEnemySlowMeleeAttack : public UMetropiaEnemyMeleeAttack
{
	GENERATED_BODY()
protected:
	virtual void OnAttackToActor(AActor* TargetActor) override;

protected:
	/**
	 * 적용할 이동속도 감소 GameplayEffect
	 * GE_Debuff_Slow 지정
	 */
	UPROPERTY(
		EditDefaultsOnly,
		BlueprintReadOnly,
		Category = "Slow")
	TSubclassOf<UGameplayEffect> SlowGameplayEffectClass;

	/**
	 * 감소량 (%)
	 * 30 = 이동속도 30% 감소
	 */
	UPROPERTY(
		EditDefaultsOnly,
		BlueprintReadOnly,
		Category = "Slow",
		meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float SlowPercent = 30.0f;
	
	// Slow 지속시간 
	UPROPERTY(
		EditDefaultsOnly,
		BlueprintReadOnly,
		Category = "Slow",
		meta = (ClampMin = "0.0"))
	float SlowDuration = 3.0f;
};
