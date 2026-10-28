#include "MetropiaEnemyWidgetComponent.h"

#include "Components/WidgetComponent.h"
#include "GameFramework/Character.h"
#include "Metropia/UI/Character/MetropiaCharacterHealthBar.h"

UMetropiaEnemyWidgetComponent::UMetropiaEnemyWidgetComponent()
{
	// TickComponent 오버라이드가 없다. 틱을 켜두면 적 수만큼 빈 틱이 등록될 뿐이다. ( 260917 : KAN-713 )
	PrimaryComponentTick.bCanEverTick = false;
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

void UMetropiaEnemyWidgetComponent::ResetForReuse()
{
	UMetropiaCharacterHealthBar* HealthBar = FindCharacterHealthBarWidget();
	HiddenWidget();
	if (IsValid(HealthBar))
	{
		HealthBar->ResetForReuse();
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
