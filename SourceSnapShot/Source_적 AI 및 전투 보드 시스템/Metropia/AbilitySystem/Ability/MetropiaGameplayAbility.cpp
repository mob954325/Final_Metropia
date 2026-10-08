/**
 * @brief : Ability에서 Base Class가 되는 UMetropiaGameplayAbility 클래스입니다
 * @authors : 이창진
 */


#include "Metropia/AbilitySystem/Ability/MetropiaGameplayAbility.h"
#include "Metropia/Player/MetropiaPlayerController.h"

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
