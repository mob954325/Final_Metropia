/**
 * @class : 캐릭터 머리 위에 있는 체력 바입니다.
 * @authors : 이창진
*/

#include "MetropiaCharacterHealthBar.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "GameFramework/Character.h"

void UMetropiaCharacterHealthBar::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshHealthBar();
}

void UMetropiaCharacterHealthBar::NativeDestruct()
{
	UnbindAttributeDelegates();

	Super::NativeDestruct();
}

/**
 *	@brief : 이 위젯이 표시해야 할 캐릭터를 등록합니다
 *	@details :
 *				1. WidgetComponent는 각 캐릭터마다 따로 생성되므로 OwnerCharacter도 각 캐릭터 자신이어야 합니다
 *				2. ASC의 Health / MaxHealth 변경 델리게이트에 연결해서 값이 바뀔 때마다 ProgressBar를 갱신합니다
 *				3. 머리 위 위젯은 로컬 플레이어가 아니라 각자 붙어있는 캐릭터의 체력을 읽어야 합니다
 */
void UMetropiaCharacterHealthBar::SetOwnerCharacter(ACharacter* InCharacter)
{
	UE_LOG(LogTemp, Warning, TEXT("SetOwnerCharacter called: %s"), *GetNameSafe(InCharacter));

	if (OwnerCharacter == InCharacter)
	{
		RefreshHealthBar();
		return;
	}

	UnbindAttributeDelegates();

	OwnerCharacter = InCharacter;
	CachedAbilitySystemComponent = GetOwnerAbilitySystemComponent();

	BindAttributeDelegates();
	RefreshHealthBar();
}

ACharacter* UMetropiaCharacterHealthBar::GetOwnerCharacter() const
{
	return OwnerCharacter;
}

float UMetropiaCharacterHealthBar::GetHealth() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetHealthAttribute());
	}

	return 0.f;
}

float UMetropiaCharacterHealthBar::GetMaxHealth() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetMaxHealthAttribute());
	}

	return 0.f;
}

float UMetropiaCharacterHealthBar::GetHealthPercent() const
{
	const float MaxHealth = GetMaxHealth();
	if (MaxHealth <= 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(GetHealth() / MaxHealth, 0.f, 1.f);
}

UAbilitySystemComponent* UMetropiaCharacterHealthBar::GetOwnerAbilitySystemComponent() const
{
	if (CachedAbilitySystemComponent)
	{
		return CachedAbilitySystemComponent;
	}

	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerCharacter);
}

void UMetropiaCharacterHealthBar::BindAttributeDelegates()
{
	UE_LOG(LogTemp, Warning, TEXT("BindAttributeDelegates: ASC = %s"), *GetNameSafe(CachedAbilitySystemComponent));

	if (!CachedAbilitySystemComponent)
	{
		return;
	}

	HealthChangedDelegateHandle = CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UMetropiaAttributeSet::GetHealthAttribute()).AddUObject(this, &UMetropiaCharacterHealthBar::HandleHealthChanged);

	MaxHealthChangedDelegateHandle = CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UMetropiaAttributeSet::GetMaxHealthAttribute()).AddUObject(this, &UMetropiaCharacterHealthBar::HandleMaxHealthChanged);
}

void UMetropiaCharacterHealthBar::UnbindAttributeDelegates()
{
	if (CachedAbilitySystemComponent)
	{
		if (HealthChangedDelegateHandle.IsValid())
		{
			CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
				UMetropiaAttributeSet::GetHealthAttribute()).Remove(HealthChangedDelegateHandle);
		}

		if (MaxHealthChangedDelegateHandle.IsValid())
		{
			CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
				UMetropiaAttributeSet::GetMaxHealthAttribute()).Remove(MaxHealthChangedDelegateHandle);
		}
	}

	HealthChangedDelegateHandle.Reset();
	MaxHealthChangedDelegateHandle.Reset();
	CachedAbilitySystemComponent = nullptr;
}

void UMetropiaCharacterHealthBar::RefreshHealthBar()
{
	if (Health_ProgressBar)
	{
		Health_ProgressBar->SetPercent(GetHealthPercent());
	}
}

void UMetropiaCharacterHealthBar::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	RefreshHealthBar();
}

void UMetropiaCharacterHealthBar::HandleMaxHealthChanged(const FOnAttributeChangeData& Data)
{
	RefreshHealthBar();
}
