/*
* [260927] 색상 데이터 에셋 참조 및 공용 게이지바 위젯 사용으로 변경
* @date 2026-09-27
*/

/*
* [260927] 체력 비율에 따른 FillColor 단계 변경 기능 추가
* @date 2026-09-27
*/

/*
* [260723] 신규 생성: MetropiaCharacterHealthBar 복사본. ProgressBar → Image + 머티리얼 파라미터로 체력 표시
* @date 2026-07-23
*/

/**
 * @class : 캐릭터 머리 위 체력 바(머티리얼 브러시 버전)입니다.
 * @authors : 이창진
*/

#include "MetropiaCappedHealthBar.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/WidgetAnimation.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "GameplayEffectTypes.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/UI/Battle/Damage/BattleProgressBarEffect.h"
#include "Metropia/UI/Character/Data/MetropiaHealthBarColorDataAsset.h"
#include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"
#include "GameFramework/Character.h"

void UMetropiaCappedHealthBar::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshHealthBar();
}

void UMetropiaCappedHealthBar::NativeDestruct()
{
	UnbindAttributeDelegates();

	Super::NativeDestruct();
}

/**
 *	@brief : GameplayCue.Character.Hit 도착 시 호출되던 피격 이벤트 분기입니다
 *	@details :
 *				피격 애니메이션 재생은 실제 체력 감소를 정확히 감지하는 HandleHealthChanged로 이관했습니다.
 *				GameplayCue 경로는 현재 위젯 애니메이션 재생에 사용되지 않으며, 이중 재생을 막기 위해 여기서는 재생하지 않습니다.
 */
void UMetropiaCappedHealthBar::OnHitCue(const FGameplayCueParameters& Parameters)
{
}

/**
 *	@brief : 이 위젯이 표시해야 할 캐릭터를 등록합니다
 *	@details :
 *				1. WidgetComponent는 각 캐릭터마다 따로 생성되므로 OwnerCharacter도 각 캐릭터 자신이어야 합니다
 *				2. ASC의 Health / MaxHealth 변경 델리게이트에 연결해서 값이 바뀔 때마다 바를 갱신합니다
 *				3. 머리 위 위젯은 로컬 플레이어가 아니라 각자 붙어있는 캐릭터의 체력을 읽어야 합니다
 */
void UMetropiaCappedHealthBar::SetOwnerCharacter(ACharacter* InCharacter)
{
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

ACharacter* UMetropiaCappedHealthBar::GetOwnerCharacter() const
{
	return OwnerCharacter;
}

float UMetropiaCappedHealthBar::GetHealth() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetHealthAttribute());
	}

	return 0.f;
}

float UMetropiaCappedHealthBar::GetMaxHealth() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetMaxHealthAttribute());
	}

	return 0.f;
}

float UMetropiaCappedHealthBar::GetHealthPercent() const
{
	const float MaxHealth = GetMaxHealth();
	if (MaxHealth <= 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(GetHealth() / MaxHealth, 0.f, 1.f);
}

// 기존 폰트 정보 전체 복사
// Size만 변경
// 다시 적용
void UMetropiaCappedHealthBar::SetFontSize(float FontSize)
{
	if (!IsValid(TextBlock_Health))
	{
		return;
	}

	FSlateFontInfo FontInfo = TextBlock_Health->GetFont();
	FontInfo.Size = FMath::Max(1, FMath::RoundToInt(FontSize));
	TextBlock_Health->SetFont(FontInfo);
}

void UMetropiaCappedHealthBar::SetFontTextContent(FText TextContent)
{
	if (!IsValid(TextBlock_Health)) return;
	TextBlock_Health->SetText(TextContent);
}

void UMetropiaCappedHealthBar::NativePreConstruct()
{
	Super::NativePreConstruct();

	SetFontSize(TextFontSize);
	if (GuageBar_Health && HealthColorDataAsset)
	{
		GuageBar_Health->SetFillColor(HealthColorDataAsset->DefaultFillColor);
	}
}

UAbilitySystemComponent* UMetropiaCappedHealthBar::GetOwnerAbilitySystemComponent() const
{
	if (CachedAbilitySystemComponent)
	{
		return CachedAbilitySystemComponent;
	}

	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerCharacter);
}

void UMetropiaCappedHealthBar::BindAttributeDelegates()
{
	if (!CachedAbilitySystemComponent)
	{
		return;
	}

	HealthChangedDelegateHandle = CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UMetropiaAttributeSet::GetHealthAttribute()).AddUObject(this, &UMetropiaCappedHealthBar::HandleHealthChanged);

	MaxHealthChangedDelegateHandle = CachedAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UMetropiaAttributeSet::GetMaxHealthAttribute()).AddUObject(this, &UMetropiaCappedHealthBar::HandleMaxHealthChanged);
}

void UMetropiaCappedHealthBar::UnbindAttributeDelegates()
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

FLinearColor UMetropiaCappedHealthBar::ResolveFillColor(float HealthPercent) const
{
	if (!HealthColorDataAsset)
	{
		return GuageBar_Health ? GuageBar_Health->FillColor : FLinearColor::Red;
	}

	const FHealthBarColorStep* Best = nullptr;
	for (const FHealthBarColorStep& Step : HealthColorDataAsset->FillColorSteps)
	{
		if (HealthPercent <= Step.Threshold && (!Best || Step.Threshold < Best->Threshold))
		{
			Best = &Step;
		}
	}

	return Best ? Best->Color : HealthColorDataAsset->DefaultFillColor;
}

void UMetropiaCappedHealthBar::RefreshHealthBar()
{
	if (GuageBar_Health)
	{
		const float HealthPercent = GetHealthPercent();
		GuageBar_Health->SetValue(HealthPercent);
		if (HealthColorDataAsset)
		{
			GuageBar_Health->SetFillColor(ResolveFillColor(HealthPercent));
		}
	}

	if (TextBlock_Health)
	{
		const int32 Health = FMath::RoundToInt(GetHealth());
		const int32 MaxHealth = FMath::RoundToInt(GetMaxHealth());
		TextBlock_Health->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Health, MaxHealth)));
	}
}

void UMetropiaCappedHealthBar::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	RefreshHealthBar();

	// 실제 체력이 감소했을 때만 피격 애니메이션을 재생한다. 클라이언트에서 Health 리플리케이트 시 호출된다
	if (Data.NewValue < Data.OldValue)
	{
		if (Bounce_BG)
		{
			PlayAnimation(Bounce_BG);
		}
		if (BounceColor_BG)
		{
			PlayAnimation(BounceColor_BG);
		}

		// 좌/우 기울기 애니메이션 중 하나를 랜덤으로 재생한다
		if (UWidgetAnimation* Tilt = FMath::RandBool() ? Tilt_Right : Tilt_Left)
		{
			PlayAnimation(Tilt);
		}

		PlayDamageSegmentEffect(Data.OldValue, Data.NewValue);
	}
}

void UMetropiaCappedHealthBar::HandleMaxHealthChanged(const FOnAttributeChangeData& Data)
{
	RefreshHealthBar();
}

UBattleProgressBarEffect* UMetropiaCappedHealthBar::FindFreeDamageEffect() const
{
	UBattleProgressBarEffect* Pool[] = { WhiteBox_0, WhiteBox_1, WhiteBox_2, WhiteBox_3 };
	for (UBattleProgressBarEffect* Effect : Pool)
	{
		if (Effect && Effect->GetVisibility() == ESlateVisibility::Collapsed)
		{
			return Effect;
		}
	}

	return nullptr;
}

/**
 *	@brief : 감소한 체력 구간에 맞춰 데미지 화이트박스를 배치하고 풀링 재생합니다
 *	@details :
 *				이미지(Health_Image) 폭을 기준으로 감소 구간(NewHealth~OldHealth)의 좌측 X와 폭을 계산합니다.
 *				현재는 공용 게이지바(GuageBar_Health)의 폭을 기준으로 계산합니다.
 *				X 위치/X 크기만 조정하고 Y는 디자인값을 유지하며, 재생이 끝나면 각 화이트박스가 스스로 Collapse 되어 풀로 반납됩니다.
 */
void UMetropiaCappedHealthBar::PlayDamageSegmentEffect(float OldHealth, float NewHealth)
{
	if (!GuageBar_Health)
	{
		return;
	}

	const float MaxHealthValue = GetMaxHealth();
	if (MaxHealthValue <= 0.f)
	{
		return;
	}

	// 풀이 모두 사용 중이면 이번 연출은 생략한다. ponytail: 동시 4회 초과는 드묾, 부족하면 풀 개수를 늘린다
	UBattleProgressBarEffect* Effect = FindFreeDamageEffect();
	if (!Effect)
	{
		return;
	}

	UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Effect->Slot);
	if (!CanvasSlot)
	{
		return;
	}

	// 이미지 폭을 기준으로 계산한다
	const float BarWidth = GuageBar_Health->GetCachedGeometry().GetLocalSize().X;
	if (BarWidth <= 0.f)
	{
		return;
	}

	const float OldPercent = FMath::Clamp(OldHealth / MaxHealthValue, 0.f, 1.f);
	const float NewPercent = FMath::Clamp(NewHealth / MaxHealthValue, 0.f, 1.f);

	const float SegmentLeft = NewPercent * BarWidth;
	const float SegmentWidth = (OldPercent - NewPercent) * BarWidth;
	if (SegmentWidth <= 0.f)
	{
		return;
	}

	const FVector2D CurrentPosition = CanvasSlot->GetPosition();
	CanvasSlot->SetPosition(FVector2D(SegmentLeft, CurrentPosition.Y));

	FVector2D CurrentSize = CanvasSlot->GetSize();
	CurrentSize.X = SegmentWidth;
	CanvasSlot->SetSize(CurrentSize);

	Effect->PlayOnce();
}
