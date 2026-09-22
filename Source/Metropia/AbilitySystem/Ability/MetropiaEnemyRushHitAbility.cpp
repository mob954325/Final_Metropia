#include "MetropiaEnemyRushHitAbility.h"

#include "Metropia/Character/MetropiaCharacter.h"

UMetropiaEnemyRushHitAbility::UMetropiaEnemyRushHitAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = FGameplayTag::RequestGameplayTag(TEXT("Enemy.Attack.1"));
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent; // GamePlayEvent payload 받게하기

	AbilityTriggers.Add(TriggerData);
}

void UMetropiaEnemyRushHitAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	const AActor* ConstTarget = TriggerEventData->Target;
	AActor* Target = const_cast<AActor*>(ConstTarget);
	
	AMetropiaCharacter* TargetCharacter = TriggerEventData ? Cast<AMetropiaCharacter>(Target) : nullptr;

	if (!IsValid(TargetCharacter) ||
		!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CallDamage(Target); // 공격 실행하기
	EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
}


