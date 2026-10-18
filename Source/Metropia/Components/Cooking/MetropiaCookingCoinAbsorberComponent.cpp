#include "MetropiaCookingCoinAbsorberComponent.h"

#include "MetropiaCookingCoinRewardComponent.h"
#include "GameFramework/Actor.h"

UMetropiaCookingCoinAbsorberComponent::UMetropiaCookingCoinAbsorberComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FVector UMetropiaCookingCoinAbsorberComponent::GetAttractionLocation() const
{
	return IsValid(GetOwner()) ? GetOwner()->GetActorTransform().TransformPosition(AttractionOffset) : FVector::ZeroVector;
}

int32 UMetropiaCookingCoinAbsorberComponent::ReceiveCoin(UMetropiaCookingCoinRewardComponent* RewardComponent,
	const FGuid& RewardId)
{
	if (!IsValid(GetOwner()) || GetOwner()->IsActorBeingDestroyed() || !GetOwner()->HasAuthority()
		|| !IsValid(RewardComponent) || RewardComponent->GetWorld() != GetWorld())
	{
		return 0;
	}
	const int32 PaidAmount = RewardComponent->SettleCoinReward(RewardId, true);
	OnCoinAbsorbed.Broadcast(PaidAmount);
	return PaidAmount;
}
