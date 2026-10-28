/*
* [260928] 체력 게이지 접근 전 위젯 객체 유효성 검사 보강
* @date 2026-09-28
*/

/*
* [260927] 체력 비율·색상·피격 구간 연출을 공용 게이지바에 연결
* @date 2026-09-27
*/

/*
* [260713] GameplayCue 피격 분기 OnHitCue 구현 - 피격 애니메이션 재생
* [260713] 피격 애니메이션 재생을 HandleHealthChanged(실제 체력 감소)로 이관 - GameplayCue 경로 미사용
* [260714] 데미지 화이트박스 풀링 재생(감소 구간 배치) 추가
* [260714] 화이트박스 위치 기준을 진행바 폭에서 캔버스 폭으로 변경
* [260714] 진행바(ScaleBox 내부)와 화이트박스 좌표계 불일치 해결 - 지오메트리 절대↔로컬 변환
* [260714] 위치 기준을 WhiteBox 캔버스의 AbsoluteSize로 변경
* [260714] Width 기준을 캔버스에서 ProgressBar 폭으로 되돌림
* [260714] 피격 시 Tilt_Left/Tilt_Right 중 하나 랜덤 재생 추가
* @date 2026-07-14
*/

#include "MetropiaCharacterHealthBar.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/WidgetAnimation.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "GameplayEffectTypes.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/UI/Battle/Damage/BattleProgressBarEffect.h"
#include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"
#include "GameFramework/Character.h"

void UMetropiaCharacterHealthBar::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureAttributeDelegatesBound();
	RefreshHealthBar();
}

void UMetropiaCharacterHealthBar::NativeDestruct()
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
void UMetropiaCharacterHealthBar::OnHitCue(const FGameplayCueParameters& Parameters)
{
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
		EnsureAttributeDelegatesBound();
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

// 기존 폰트 정보 전체 복사
// Size만 변경
// 다시 적용
void UMetropiaCharacterHealthBar::SetFontSize(float FontSize)
{
	if (!IsValid(TextBlock_Health))
	{
		return;
	}
	
	FSlateFontInfo FontInfo = TextBlock_Health->GetFont();
	FontInfo.Size = FMath::Max(1, FMath::RoundToInt(FontSize));
	TextBlock_Health->SetFont(FontInfo);
}

void UMetropiaCharacterHealthBar::SetFontTextContent(FText TextContent)
{
	if (!IsValid(TextBlock_Health)) return;
	TextBlock_Health->SetText(TextContent);
}

void UMetropiaCharacterHealthBar::NativePreConstruct()
{
	Super::NativePreConstruct();
	SetFontSize(TextFontSize);
	ApplyFillStyle();
}

void UMetropiaCharacterHealthBar::ApplyFillStyle()
{
	if (!IsValid(Health_ProgressBar))
	{
		return;
	}

	Health_ProgressBar->SetFillColor(FillColor);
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

void UMetropiaCharacterHealthBar::EnsureAttributeDelegatesBound()
{
	if (!IsValid(OwnerCharacter) || HealthChangedDelegateHandle.IsValid())
	{
		return;
	}

	CachedAbilitySystemComponent = GetOwnerAbilitySystemComponent();
	BindAttributeDelegates();
}

void UMetropiaCharacterHealthBar::ResetForReuse()
{
	// 이전 생에서 재생 중이던 피격 연출(바운스/기울기/화이트박스)이 되살아난 뒤에 이어 재생되지 않게 멈춘다.
	StopAllAnimations();
	for (UBattleProgressBarEffect* Effect : { WhiteBox_0.Get(), WhiteBox_1.Get(), WhiteBox_2.Get(), WhiteBox_3.Get() })
	{
		if (IsValid(Effect))
		{
			Effect->StopAllAnimations();
			Effect->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	EnsureAttributeDelegatesBound();
	RefreshHealthBar(/*bImmediate=*/true);
}

void UMetropiaCharacterHealthBar::RefreshHealthBar(bool bImmediate)
{
	if (IsValid(Health_ProgressBar))
	{
		if (bImmediate)
		{
			Health_ProgressBar->SetValueImmediate(GetHealthPercent());
		}
		else
		{
			Health_ProgressBar->SetValue(GetHealthPercent());
		}
	}

	if (TextBlock_Health)
	{
		const int32 Health = FMath::RoundToInt(GetHealth());
		const int32 MaxHealth = FMath::RoundToInt(GetMaxHealth());
		TextBlock_Health->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Health, MaxHealth)));
	}
}

void UMetropiaCharacterHealthBar::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	// UE_LOG(LogTemp, Warning, TEXT("HandleHealthChanged: Owner=%s Old=%f New=%f MaxHealth=%f Percent=%f"),
		// *GetNameSafe(OwnerCharacter), Data.OldValue, Data.NewValue, GetMaxHealth(), GetHealthPercent());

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

void UMetropiaCharacterHealthBar::HandleMaxHealthChanged(const FOnAttributeChangeData& Data)
{
	RefreshHealthBar();
}

UBattleProgressBarEffect* UMetropiaCharacterHealthBar::FindFreeDamageEffect() const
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
 *				게이지바 폭을 기준으로 감소 구간(NewHealth~OldHealth)의 좌측 X와 폭을 계산합니다.
 *				X 위치/X 크기만 조정하고 Y는 디자인값을 유지하며, 재생이 끝나면 각 화이트박스가 스스로 Collapse 되어 풀로 반납됩니다.
 */
void UMetropiaCharacterHealthBar::PlayDamageSegmentEffect(float OldHealth, float NewHealth)
{
	if (!IsValid(Health_ProgressBar))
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

	// 게이지바 폭을 기준으로 계산한다
	const float BarWidth = Health_ProgressBar->GetCachedGeometry().GetLocalSize().X;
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
