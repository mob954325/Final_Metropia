// Created By Gorange 2026.04

#include "SkillSlotUserWidget.h"

#include "GameplayEffectTypes.h"
#include "Components/ProgressBar.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "AbilitySystemComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void USkillSlotUserWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 텍스트 소수점 1자리로 표시할 포멧
	UITimerFormat.MinimumFractionalDigits = 1;
	UITimerFormat.MaximumFractionalDigits = 1;

	// 텍스트박스, 프로그래스이미지 숨기기
	SetPlaying(false);

	// 이미지 설정
	SkillIconImage->SetBrushFromTexture(SkillImage);

	// ASC 가져오기
	if (AMetropiaCharacter* aliceCharacter = Cast<AMetropiaCharacter>(GetOwningPlayer()->GetCharacter()))
		CachedAbilitySystemComponent = GetOwnerAbilitySystemComponent(aliceCharacter);

	// 이벤트 바인드
	BindCoolDownEvent();
}

void USkillSlotUserWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 쿨다운 효과 재생
	if (bIsPlaying)
	{
		CoolDownElipsed += InDeltaTime;
		CoolDownCountText->SetText(FText::AsNumber(CoolDownTimer-CoolDownElipsed, &UITimerFormat));
		SetProgressValue(1.0f - (CoolDownTimer-CoolDownElipsed) / CoolDownTimer);

		if (CoolDownElipsed > CoolDownTimer)
		{
			SetPlaying(false);
		}
	}
}

// ASC 가져오기 함수
UAbilitySystemComponent* USkillSlotUserWidget::GetOwnerAbilitySystemComponent(AActor* OwnerActor) const
{
	if (!OwnerActor)
	{
		UKismetSystemLibrary::PrintString(GetWorld(),TEXT("USkillSlotUserWidget::GetOwnerAbilitySystemComponent : Owner not exist !!"));
		return nullptr;
	}

	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerActor);
}

// 이펙트 추가시 실행되는 이벤트 추가
void USkillSlotUserWidget::BindCoolDownEvent()
{
	if (CachedAbilitySystemComponent && CoolDownTag.IsValid())
	{
		FOnGameplayEffectTagCountChanged& changeEvent = CachedAbilitySystemComponent->RegisterGameplayTagEvent(CoolDownTag);
		SkillCooldownHandle = changeEvent.AddUObject(this, &USkillSlotUserWidget::StartCoolDownEvent);
	}
	else
	{
		UKismetSystemLibrary::PrintString(GetWorld(),TEXT("USkillSlotUserWidget::BindCoolDownEvent : CachedAbilitySystemComponent not exist !!"));
	}
}

// 이펙트 재생 플래그 설정
void USkillSlotUserWidget::SetPlaying(bool IsPlaying)
{
	// 카운트 텍스트박스, 프로그래스바 숨기기
	if (IsPlaying)
	{
		CoolDownCountText->SetVisibility(ESlateVisibility::Visible);
		ProgressImage->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		CoolDownCountText->SetVisibility(ESlateVisibility::Hidden);
		ProgressImage->SetVisibility(ESlateVisibility::Hidden);
	}

	bIsPlaying = IsPlaying;
}

// 쿨다운 효과 재생설정
void USkillSlotUserWidget::StartCoolDownEffect(float CoolDownTime)
{
	CoolDownTimer = CoolDownTime;
	CoolDownElipsed = 0.0f;
	SetPlaying(true);
}

// 프로그래스바 값 변경함수
void USkillSlotUserWidget::SetProgressValue(float Value)
{
	if (ProgressImage)
	{
		ProgressImage->GetDynamicMaterial()->SetScalarParameterValue(FName("Progress"), FMath::Clamp(Value, 0.0f, 1.0f));
	}
}

// 쿨다운 이벤트 델리게이트 전달함수
void USkillSlotUserWidget::StartCoolDownEvent(const FGameplayTag Tag, int32 NewCount)
{
	// 설정된 태그확인, 바인딩 확인
	if (Tag != CoolDownTag || !SkillCooldownHandle.IsValid())
	{
		return;
	}

	if (NewCount > 0)
	{
		// 스킬 이펙트 정보 가져오기
		FGameplayEffectQuery effectQuery =
			FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(CoolDownTag));
		TArray<float> effectTimes = CachedAbilitySystemComponent->GetActiveEffectsDuration(effectQuery);

		// 총 합산시간 구하기
		float totalTime = 0.0f;
		for (const auto& effectTime : effectTimes)
		{
			totalTime += effectTime;
		}

		// 이펙트 재생시키기
		StartCoolDownEffect(totalTime);
		//UKismetSystemLibrary::PrintString(GetWorld(),TEXT("USkillSlotUserWidget::StartCoolDownEvent : StartPlay !!"));
	}
}
