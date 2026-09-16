/*
* [260720] 신규 생성: 캐릭터 위에 띄우는 원형 스로틀(스태미나) 바
*/

#include "MetropiaStaminaThrottleBar.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/TextBlock.h"
#include "GameplayEffectTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "GameFramework/Character.h"

namespace
{
	// M_ThrottleBar 머티리얼의 채움 스칼라 파라미터 이름
	const FName ThrottleProgressParam(TEXT("Progress"));
	// M_ThrottleBar 머티리얼의 채움 색상 벡터 파라미터 이름
	const FName ThrottleFillColorParam(TEXT("FillColor"));
}

void UMetropiaStaminaThrottleBar::NativeConstruct()
{
	Super::NativeConstruct();

	// 이미지 브러시로부터 동적 머티리얼 인스턴스를 1회 생성해 캐시
	if (Throttle_Image)
	{
		ThrottleMID = Throttle_Image->GetDynamicMaterial();
	}

	// Pop_Out 종료 시점에 Collapsed를 적용하기 위해 콜백을 1회 바인드
	if (Pop_Out)
	{
		FWidgetAnimationDynamicEvent FinishedDelegate;
		FinishedDelegate.BindDynamic(this, &UMetropiaStaminaThrottleBar::HandlePopOutFinished);
		BindToAnimationFinished(Pop_Out, FinishedDelegate);
	}

	RefreshThrottleBar();
}

void UMetropiaStaminaThrottleBar::NativeDestruct()
{
	UnbindAttributeDelegates();

	Super::NativeDestruct();
}

void UMetropiaStaminaThrottleBar::SetOwnerCharacter(ACharacter* InCharacter)
{
	if (OwnerCharacter == InCharacter)
	{
		RefreshThrottleBar();
		return;
	}

	UnbindAttributeDelegates();

	OwnerCharacter = InCharacter;
	CachedAbilitySystemComponent = GetOwnerAbilitySystemComponent();

	BindAttributeDelegates();
	RefreshThrottleBar();
}

ACharacter* UMetropiaStaminaThrottleBar::GetOwnerCharacter() const
{
	return OwnerCharacter;
}

float UMetropiaStaminaThrottleBar::GetStamina() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetStaminaAttribute());
	}

	return 0.f;
}

float UMetropiaStaminaThrottleBar::GetMaxStamina() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetMaxStaminaAttribute());
	}

	return 0.f;
}

float UMetropiaStaminaThrottleBar::GetStaminaPercent() const
{
	const float MaxStamina = GetMaxStamina();
	if (MaxStamina <= 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(GetStamina() / MaxStamina, 0.f, 1.f);
}

UAbilitySystemComponent* UMetropiaStaminaThrottleBar::GetOwnerAbilitySystemComponent() const
{
	if (CachedAbilitySystemComponent)
	{
		return CachedAbilitySystemComponent;
	}

	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerCharacter);
}

void UMetropiaStaminaThrottleBar::BindAttributeDelegates()
{
	if (!CachedAbilitySystemComponent)
	{
		return;
	}

	StaminaChangedDelegateHandle = CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UMetropiaAttributeSet::GetStaminaAttribute()).AddUObject(this, &UMetropiaStaminaThrottleBar::HandleStaminaChanged);

	MaxStaminaChangedDelegateHandle = CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UMetropiaAttributeSet::GetMaxStaminaAttribute()).AddUObject(this, &UMetropiaStaminaThrottleBar::HandleMaxStaminaChanged);
}

void UMetropiaStaminaThrottleBar::UnbindAttributeDelegates()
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

FLinearColor UMetropiaStaminaThrottleBar::ResolveFillColor(float StaminaPercent) const
{
	// 비율 이하인 구간 중 가장 낮은 임계값(가장 위급한 단계)의 색을 선택
	const FStaminaThrottleColorStep* Best = nullptr;
	for (const FStaminaThrottleColorStep& Step : FillColorSteps)
	{
		if (StaminaPercent <= Step.Threshold && (!Best || Step.Threshold < Best->Threshold))
		{
			Best = &Step;
		}
	}

	return Best ? Best->Color : DefaultFillColor;
}

void UMetropiaStaminaThrottleBar::RefreshThrottleBar()
{
	if (ThrottleMID)
	{
		const float StaminaPercent = GetStaminaPercent();
		ThrottleMID->SetScalarParameterValue(ThrottleProgressParam, StaminaPercent);
		ThrottleMID->SetVectorParameterValue(ThrottleFillColorParam, ResolveFillColor(StaminaPercent));
	}

	if (TextBlock_Stamina)
	{
		const int32 Stamina = FMath::RoundToInt(GetStamina());
		const int32 MaxStamina = FMath::RoundToInt(GetMaxStamina());
		TextBlock_Stamina->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Stamina, MaxStamina)));
	}

	UpdateVisibilityState();
}

void UMetropiaStaminaThrottleBar::UpdateVisibilityState()
{
	if (!MainOverlay)
	{
		return;
	}

	// 데이터가 없을 때(Max<=0)는 Stamina==Max==0 → 최대치로 간주되어 숨김 상태로 시작
	const bool bAtMax = GetStamina() >= GetMaxStamina() - KINDA_SMALL_NUMBER;

	// 최초 1회는 무조건 반영, 이후에는 상태가 바뀔 때만 처리(엣지 감지)
	if (bVisibilityInitialized && bAtMax == bIsAtMaxStamina)
	{
		return;
	}

	const bool bWasInitialized = bVisibilityInitialized;
	bIsAtMaxStamina = bAtMax;
	bVisibilityInitialized = true;

	if (bAtMax)
	{
		if (Pop_In)
		{
			StopAnimation(Pop_In);
		}

		// 최초 진입은 애니 없이 즉시 숨김, 이후 최대치 도달은 Pop_Out 재생 후 종료 콜백에서 숨김
		if (bWasInitialized && Pop_Out)
		{
			PlayAnimation(Pop_Out);
		}
		else
		{
			MainOverlay->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	else
	{
		if (Pop_Out)
		{
			StopAnimation(Pop_Out);
		}

		MainOverlay->SetVisibility(ESlateVisibility::HitTestInvisible);

		// 최초 진입은 애니 없이 표시, 이후 최대치 이탈은 Pop_In 재생
		if (bWasInitialized && Pop_In)
		{
			PlayAnimation(Pop_In);
		}
	}
}

void UMetropiaStaminaThrottleBar::HandlePopOutFinished()
{
	// 애니 종료 시점에도 여전히 최대치일 때만 숨김 (재생 중 스태미나가 다시 줄면 표시 유지)
	if (MainOverlay && bIsAtMaxStamina)
	{
		MainOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMetropiaStaminaThrottleBar::HandleStaminaChanged(const FOnAttributeChangeData& Data)
{
	RefreshThrottleBar();
}

void UMetropiaStaminaThrottleBar::HandleMaxStaminaChanged(const FOnAttributeChangeData& Data)
{
	RefreshThrottleBar();
}
