/**
 * @class : Ability에서 구르기를 관리하는 UMetropiaRollAbility 클래스
 * @authors : 이창진
*/


#include "MetropiaRollAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaRollAbility::UMetropiaRollAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationOwnedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
}

void UMetropiaRollAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo());
	if (!MetropiaCharacter || !MetropiaCharacter->CanAffordStaminaCost(RollStaminaCost))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MetropiaCharacter->TryConsumeStamina(RollStaminaCost);

	SetCanBeCanceled(false);

	AActor* AvatarActor = MetropiaCharacter;
	if (!AvatarActor->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag MontageTag = RollMontageTag.IsValid() ? RollMontageTag : GameplayTags.Montage_Roll;
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(AvatarActor, MontageTag);
	if (!MontageTagContainer.Montage)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("UMetropiaRollAbility: Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, MontageTagContainer.Montage);
	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnRollFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnRollFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnRollFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnRollFinished);
	MontageTask->ReadyForActivation();
}

void UMetropiaRollAbility::OnRollFinished()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}
