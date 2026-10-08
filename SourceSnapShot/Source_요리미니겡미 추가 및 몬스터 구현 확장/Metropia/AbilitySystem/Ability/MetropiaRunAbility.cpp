#include "MetropiaRunAbility.h"

#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaRunAbility::UMetropiaRunAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	StartupInputTag = GameplayTags.InputTag_Shift;
	ActivationOwnedTags.AddTag(GameplayTags.State_Running);
	ActivationBlockedTags.AddTag(GameplayTags.State_Running);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_Aiming);
	ActivationBlockedTags.AddTag(GameplayTags.State_Reloading);

	// CancelAbilities()는 ActivationOwnedTags가 아니라 이 AssetTags를 기준으로 어빌리티를 찾으므로
	// 스태미나 고갈/조준 시작 시 이 어빌리티를 강제 종료하려면 여기에도 State.Running을 넣어줘야 한다.
	SetAssetTags(FGameplayTagContainer(GameplayTags.State_Running));
}

void UMetropiaRunAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(MetropiaCharacter) || !MetropiaCharacter->CanStartRunning())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MetropiaCharacter->SetRunning(true);
}

void UMetropiaRunAbility::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	if (AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo()))
	{
		MetropiaCharacter->SetRunning(false);
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaRunAbility::InputReleased(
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
