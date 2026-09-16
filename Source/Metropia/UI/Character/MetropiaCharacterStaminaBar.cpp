/**
 * @class : HUD에 표시되는 스태미나 바입니다.
 * @authors : 이창진
*/

#include "MetropiaCharacterStaminaBar.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/TextBlock.h"
#include "GameplayEffectTypes.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "GameFramework/Character.h"

void UMetropiaCharacterStaminaBar::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshStaminaBar();
}

void UMetropiaCharacterStaminaBar::NativeDestruct()
{
	UnbindAttributeDelegates();

	Super::NativeDestruct();
}

void UMetropiaCharacterStaminaBar::SetOwnerCharacter(ACharacter* InCharacter)
{
	if (OwnerCharacter == InCharacter)
	{
		RefreshStaminaBar();
		return;
	}

	UnbindAttributeDelegates();

	OwnerCharacter = InCharacter;
	CachedAbilitySystemComponent = GetOwnerAbilitySystemComponent();

	BindAttributeDelegates();
	RefreshStaminaBar();
}

ACharacter* UMetropiaCharacterStaminaBar::GetOwnerCharacter() const
{
	return OwnerCharacter;
}

float UMetropiaCharacterStaminaBar::GetStamina() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetStaminaAttribute());
	}

	return 0.f;
}

float UMetropiaCharacterStaminaBar::GetMaxStamina() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetMaxStaminaAttribute());
	}

	return 0.f;
}

float UMetropiaCharacterStaminaBar::GetStaminaPercent() const
{
	const float MaxStamina = GetMaxStamina();
	if (MaxStamina <= 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(GetStamina() / MaxStamina, 0.f, 1.f);
}

UAbilitySystemComponent* UMetropiaCharacterStaminaBar::GetOwnerAbilitySystemComponent() const
{
	if (CachedAbilitySystemComponent)
	{
		return CachedAbilitySystemComponent;
	}

	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerCharacter);
}

void UMetropiaCharacterStaminaBar::BindAttributeDelegates()
{
	if (!CachedAbilitySystemComponent)
	{
		return;
	}

	StaminaChangedDelegateHandle = CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UMetropiaAttributeSet::GetStaminaAttribute()).AddUObject(this, &UMetropiaCharacterStaminaBar::HandleStaminaChanged);

	MaxStaminaChangedDelegateHandle = CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UMetropiaAttributeSet::GetMaxStaminaAttribute()).AddUObject(this, &UMetropiaCharacterStaminaBar::HandleMaxStaminaChanged);
}

void UMetropiaCharacterStaminaBar::UnbindAttributeDelegates()
{
	if (CachedAbilitySystemComponent)
	{
		if (StaminaChangedDelegateHandle.IsValid())
		{
			CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
				UMetropiaAttributeSet::GetStaminaAttribute()).Remove(StaminaChangedDelegateHandle);
		}

		if (MaxStaminaChangedDelegateHandle.IsValid())
		{
			CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
				UMetropiaAttributeSet::GetMaxStaminaAttribute()).Remove(MaxStaminaChangedDelegateHandle);
		}
	}

	StaminaChangedDelegateHandle.Reset();
	MaxStaminaChangedDelegateHandle.Reset();
	CachedAbilitySystemComponent = nullptr;
}

void UMetropiaCharacterStaminaBar::RefreshStaminaBar()
{
	if (Stamina_ProgressBar)
	{
		Stamina_ProgressBar->SetPercent(GetStaminaPercent());
	}

	if (TextBlock_Stamina)
	{
		const int32 Stamina = FMath::RoundToInt(GetStamina());
		const int32 MaxStamina = FMath::RoundToInt(GetMaxStamina());
		TextBlock_Stamina->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Stamina, MaxStamina)));
	}
}

void UMetropiaCharacterStaminaBar::HandleStaminaChanged(const FOnAttributeChangeData& Data)
{
	RefreshStaminaBar();
}

void UMetropiaCharacterStaminaBar::HandleMaxStaminaChanged(const FOnAttributeChangeData& Data)
{
	RefreshStaminaBar();
}
