#pragma once

#include "CoreMinimal.h"
#include "MetropiaDamageGameplayAbility.h"
#include "MetropiaEnemyRushHitAbility.generated.h"

/**
 * @brief 돌진 피격 시 실행될 게임 어빌리티
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaEnemyRushHitAbility : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()
public:
	UMetropiaEnemyRushHitAbility();
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
