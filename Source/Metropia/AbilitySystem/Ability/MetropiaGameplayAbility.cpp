/**
 * @brief : Ability에서 Base Class가 되는 UMetropiaGameplayAbility 클래스입니다
 * @authors : 이창진
 */


#include "Metropia/AbilitySystem/Ability/MetropiaGameplayAbility.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "AbilitySystemComponent.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_AbilityLocked, "State.AbilityLocked", "어빌리티 발동 잠금. 계단 순간이동 연출 중에 붙는다 (KAN-904)");

bool UMetropiaGameplayAbility::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	return !(AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(TAG_State_AbilityLocked));
}

UInv_InventoryComponent* UMetropiaGameplayAbility::GetOwnerInventoryComponent() const
{
	return GetOwnerInventoryComponentFromActorInfo(GetCurrentActorInfo());
}

UInv_InventoryComponent* UMetropiaGameplayAbility::GetOwnerInventoryComponentFromActorInfo(const FGameplayAbilityActorInfo* ActorInfo) const
{
	APlayerController* PlayerController = ActorInfo ? ActorInfo->PlayerController.Get() : nullptr;
	AMetropiaPlayerController* MetropiaPlayerController = Cast<AMetropiaPlayerController>(PlayerController);
	return IsValid(MetropiaPlayerController) ? MetropiaPlayerController->GetPlayerInventoryComponent() : nullptr;
}

float UMetropiaGameplayAbility::CalculateProcessPercent(float Duration, float ElapsedTime)
{
	if (Duration <= 0.0f)
	{
		return 1.0f;
	}

	return FMath::Clamp(ElapsedTime / Duration, 0.0f, 1.0f);
}

int32 UMetropiaGameplayAbility::CalculateProcessRemainingSeconds(float Duration, float ElapsedTime)
{
	const float RemainingTime = FMath::Max(0.0f, Duration - ElapsedTime);
	return FMath::Max(0, FMath::CeilToInt(RemainingTime));
}
