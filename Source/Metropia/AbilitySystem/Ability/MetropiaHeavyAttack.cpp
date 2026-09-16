/**
 * @class : Ability에서 근접 강한 공격을 관리하는 UMetropiaHeavyAttack 클래스입니다
 * @authors : 이창진
 */


#include "MetropiaHeavyAttack.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

struct FInv_EquipmentFragment;
struct FInv_ItemManifest;
class UInv_InventoryItem;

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
	if (!IsEquippedWeapon() ||!CommitAbility(Handle, ActorInfo, ActivationInfo))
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

bool UMetropiaHeavyAttack::IsEquippedWeapon()
{
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent))
	{
		return false;
	}

	const FGameplayTag WeaponItemType = FGameplayTag::RequestGameplayTag(FName(TEXT("GameItems.Equipment.Weapons")), false);
	if (!WeaponItemType.IsValid())
	{
		return false;
	}

	for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
	{
		if (!IsValid(EquippedItem))
		{
			continue;
		}

		const FInv_ItemManifest& ItemManifest = EquippedItem->GetItemManifest();
		if (ItemManifest.GetItemType().MatchesTag(WeaponItemType))
		{
			return true;
		}

		if (const FInv_EquipmentFragment* EquipmentFragment = ItemManifest.GetFragmentOfType<FInv_EquipmentFragment>())
		{
			if (EquipmentFragment->GetEquipmentType().MatchesTag(WeaponItemType))
			{
				return true;
			}
		}
	}

	return false;
}

void UMetropiaHeavyAttack::OnHeavyAttackFinished()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}
