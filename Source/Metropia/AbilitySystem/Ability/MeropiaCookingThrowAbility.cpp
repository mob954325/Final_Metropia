#include "MeropiaCookingThrowAbility.h"

#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

UMeropiaCookingThrowAbility::UMeropiaCookingThrowAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

void UMeropiaCookingThrowAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	AMeropiaCookingLevelCharacter* AvatarCharacter = Cast<AMeropiaCookingLevelCharacter>(GetAvatarActorFromActorInfo());
	const UMeropiaCookingHeldItemComponent* HeldItemComponent = IsValid(AvatarCharacter)
		? AvatarCharacter->GetHeldItemComponent()
		: nullptr;

	const bool bIsHoldingItem = IsValid(HeldItemComponent) && HeldItemComponent->IsHolding();
	if (!bIsHoldingItem)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 앞으로 던지지 않고, 캐릭터가 참조한 쓰레기통의 Billboard 위치에 드랍한 뒤 제거한다.
	const bool bDiscarded = AvatarCharacter->TryDiscardHeldItemToTrashCan();

	if (bDiscarded)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_Throw, FVector::ZeroVector);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, !bDiscarded);
}
