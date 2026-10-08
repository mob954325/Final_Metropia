#include "MetropiaInteractionComponent.h"

#include "MetropiaCombatComponent.h"

UMetropiaInteractionComponent::UMetropiaInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

/**
 * @brief : 전체 상호작용 몽타주 목록을 반환합니다
 * @details :
 *		Character의 InteractableInterface 구현에서 Ability 쪽으로 전달됩니다
 *		디버그나 전체 목록 조회가 필요할 때 사용할 수 있습니다
 */
TArray<FInteractionMontageContainer> UMetropiaInteractionComponent::GetInteractionMontages() const
{
	return InteractionMontages;
}

/**
 * @brief : 태그와 일치하는 상호작용 몽타주 데이터를 찾습니다
 * @details :
 *			못 찾으면 빈 FInteractionMontageContainer를 반환해서 Ability 쪽에서 실패 처리합니다
 *			Montage.Interaction.Start / Loop / End 같은 태그로 필요한 몽타주를 고릅니다
 */
FInteractionMontageContainer UMetropiaInteractionComponent::GetInteractionMontageByTag(const FGameplayTag& InteractionTag) const
{
	for (const FInteractionMontageContainer& MontageContainer : InteractionMontages)
	{
		if (MontageContainer.InteractionTag == InteractionTag)
		{
			return MontageContainer;
		}
	}

	return FInteractionMontageContainer();
}

/**
 * @brief : 상호작용에 필요한 소켓 위치를 가져옵니다
 * @details :
 *			먼저 InteractionTag로 몽타주 데이터를 찾습니다
 *			그 데이터 안의 InteractionSocketTag를 CombatComponent에 넘겨 실제 위치를 얻습니다
 *			실제 소켓 계산은 CombatComponent의 전투 소켓 함수를 재사용합니다
 */
FVector UMetropiaInteractionComponent::GetInteractionSocketLocation(const FGameplayTag& InteractionTag) const
{
	const FInteractionMontageContainer MontageContainer = GetInteractionMontageByTag(InteractionTag);
	if (const AActor* Owner = GetOwner())
	{
		if (const UMetropiaCombatComponent* CombatComponent = Owner->FindComponentByClass<UMetropiaCombatComponent>())
		{
			return CombatComponent->GetCombatSocketLocation(MontageContainer.InteractionSocketTag);
		}
	}

	return FVector();
}
