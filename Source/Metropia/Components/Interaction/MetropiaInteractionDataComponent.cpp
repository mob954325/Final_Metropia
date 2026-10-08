/*
* [261002] 상호작용 데이터 설정과 변경 알림 구현
* @date 2026-10-02
*/

#include "MetropiaInteractionDataComponent.h"

UMetropiaInteractionDataComponent::UMetropiaInteractionDataComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaInteractionDataComponent::SetTargetName(const FText& InTargetName)
{
	TargetDisplayName = InTargetName;
	OnInteractionDataChanged.Broadcast();
}

void UMetropiaInteractionDataComponent::SetInteractionActions(const TArray<FText>& InActionTexts)
{
	InteractionActionTexts = InActionTexts;
	OnInteractionDataChanged.Broadcast();
}

void UMetropiaInteractionDataComponent::SetInteractionData(
	const FText& InTargetName, const TArray<FText>& InActionTexts)
{
	TargetDisplayName = InTargetName;
	InteractionActionTexts = InActionTexts;
	OnInteractionDataChanged.Broadcast();
}

void UMetropiaInteractionDataComponent::ClearInteractionData()
{
	SetInteractionData(FText::GetEmpty(), TArray<FText>());
}

#if WITH_EDITOR
void UMetropiaInteractionDataComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	OnInteractionDataChanged.Broadcast();
}
#endif
