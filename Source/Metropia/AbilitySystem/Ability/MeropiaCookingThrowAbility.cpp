#include "MeropiaCookingThrowAbility.h"

#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "GameFramework/Character.h"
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
	ACharacter* AvatarCharacter = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	UMeropiaCookingHeldItemComponent* HeldItemComponent = IsValid(AvatarCharacter)
		? AvatarCharacter->FindComponentByClass<UMeropiaCookingHeldItemComponent>()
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

	const FVector ThrowDirection = AvatarCharacter->GetActorForwardVector();
	const bool bThrown = HeldItemComponent->TryThrow(AvatarCharacter->GetActorLocation(), ThrowDirection, ThrowSpeed);

	if (bThrown)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_Throw, FVector::ZeroVector);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, !bThrown);
}
