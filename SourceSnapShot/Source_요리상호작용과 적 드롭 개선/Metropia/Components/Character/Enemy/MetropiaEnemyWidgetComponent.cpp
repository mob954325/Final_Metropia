#include "MetropiaEnemyWidgetComponent.h"

#include "Components/WidgetComponent.h"
#include "GameFramework/Character.h"
#include "Metropia/UI/Character/MetropiaCharacterHealthBar.h"

UMetropiaEnemyWidgetComponent::UMetropiaEnemyWidgetComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

/**
 * @brief view 데이터 초기화 캐릭터에서 초기화한다
 */
void UMetropiaEnemyWidgetComponent::InitializeView()
{
	InitializeCharacterHealthBar();
}

void UMetropiaEnemyWidgetComponent::HiddenWidget()
{
	if (CachedCharacterHealthBar)
	{
		CachedCharacterHealthBar->SetVisibility(ESlateVisibility::Collapsed);
		CachedCharacterHealthBar->SetIsEnabled(false);
	}
}

void UMetropiaEnemyWidgetComponent::ShowWidget()
{
	if (CachedCharacterHealthBar)
	{
		CachedCharacterHealthBar->SetVisibility(ESlateVisibility::HitTestInvisible);
		CachedCharacterHealthBar->SetIsEnabled(true);
	}
}

UMetropiaCharacterHealthBar* UMetropiaEnemyWidgetComponent::FindCharacterHealthBarWidget()
{
	if (IsValid(CachedCharacterHealthBar))
	{
		return CachedCharacterHealthBar;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	TArray<UWidgetComponent*> WidgetComponents;
	Owner->GetComponents<UWidgetComponent>(WidgetComponents);

	for (UWidgetComponent* WidgetComponent : WidgetComponents)
	{
		if (!WidgetComponent)
		{
			continue;
		}

		if (!WidgetComponent->GetUserWidgetObject())
		{
			WidgetComponent->InitWidget();
		}

		if (UMetropiaCharacterHealthBar* HealthBar = Cast<UMetropiaCharacterHealthBar>(WidgetComponent->GetUserWidgetObject()))
		{
			CachedCharacterHealthBar = HealthBar;
			return CachedCharacterHealthBar;
		}
	}

	return nullptr;
}

void UMetropiaEnemyWidgetComponent::InitializeCharacterHealthBar()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	TArray<UWidgetComponent*> WidgetComponents;
	Owner->GetComponents<UWidgetComponent>(WidgetComponents);

	for (UWidgetComponent* WidgetComponent : WidgetComponents)
	{
		if (!WidgetComponent)
		{
			continue;
		}

		WidgetComponent->InitWidget();
		if (UMetropiaCharacterHealthBar* HealthBar = Cast<UMetropiaCharacterHealthBar>(WidgetComponent->GetUserWidgetObject()))
		{
			HealthBar->SetOwnerCharacter(Cast<ACharacter>(Owner));
			CachedCharacterHealthBar = HealthBar;
		}
	}
}
