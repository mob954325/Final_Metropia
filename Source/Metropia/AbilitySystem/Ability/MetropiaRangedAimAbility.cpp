#include "MetropiaRangedAimAbility.h"

#include "AbilitySystemComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaRangedAimAbility::UMetropiaRangedAimAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	StartupInputTag = GameplayTags.InputTag_RMB;
	ActivationOwnedTags.AddTag(GameplayTags.State_Aiming);
	ActivationBlockedTags.AddTag(GameplayTags.State_Aiming);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_Reloading);
}

void UMetropiaRangedAimAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(MetropiaCharacter) || !CanStartRangedAim())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo())
	{
		FGameplayTagContainer RunningTags;
		RunningTags.AddTag(FMetropiaGameplayTags::Get().State_Running);
		AbilitySystemComponent->CancelAbilities(&RunningTags);
	}

	MetropiaCharacter->SetRangedAiming(true);
}

void UMetropiaRangedAimAbility::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	if (AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo()))
	{
		MetropiaCharacter->SetRangedAiming(false);
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaRangedAimAbility::InputReleased(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputReleased(Handle, ActorInfo, ActivationInfo);

	if (IsActive())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
	}
}

bool UMetropiaRangedAimAbility::CanStartRangedAim() const
{
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent))
	{
		return false;
	}

	for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
	{
		if (!IsValid(EquippedItem))
		{
			continue;
		}

		const FInv_WeaponAmmoFragment* AmmoFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponAmmoFragment>();
		if (AmmoFragment && AmmoFragment->IsValidRangedWeapon())
		{
			return true;
		}
	}

	return false;
}
