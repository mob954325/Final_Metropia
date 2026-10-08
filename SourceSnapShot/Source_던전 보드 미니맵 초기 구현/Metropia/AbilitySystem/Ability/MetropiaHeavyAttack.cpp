/**
 * @class : Ability에서 근접 강한 공격을 관리하는 UMetropiaHeavyAttack 클래스입니다
 * @authors : 이창진
 */


#include "MetropiaHeavyAttack.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Metropia/Interaction/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaHeavyAttack::UMetropiaHeavyAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationOwnedTags.AddTag(GameplayTags.State_HeavyAttack);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_HeavyAttack);
}

void UMetropiaHeavyAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                        const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                        const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor || !AvatarActor->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag MontageTag = AttackMontageTag.IsValid() ? AttackMontageTag : GameplayTags.Montage_Attack_5;
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(AvatarActor, MontageTag);
	if (!MontageTagContainer.Montage)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("UMetropiaHeavyAttack: Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, MontageTagContainer.Montage);
	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnHeavyAttackFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnHeavyAttackFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnHeavyAttackFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnHeavyAttackFinished);
	MontageTask->ReadyForActivation();
}

void UMetropiaHeavyAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaHeavyAttack::OnHeavyAttackFinished()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}
