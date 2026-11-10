/*
* [261109] 독립 WBP의 배경/텍스트 배치를 보존하고 알림 효과와 수명을 직접 관리
* @date 2026-11-09
*/
/*
* [261104] 화면 고정 알림에도 효과 DT의 ScreenOffset 적용
* @date 2026-11-04
*/
/*
* [261104] 위치 설정 뒤 앵커를 적용하고 DT 페이드 계산을 안내 박스와 공유
* @date 2026-11-04
*/
/*
* [261104] 화면 고정 경고는 상단 중앙 앵커를 사용하고 액터 위치 투영 생략
* @date 2026-11-04
*/
/*
* [261006] DT 효과 적용, 호출기 화면 투영, 반복 페이드 및 수명 정리 구현
* [261006] InteractionBar 위치 기준을 제거하고 부모 액터 위치 기준으로 투영
* [261006] 아이콘 컴포넌트의 기준점 위치를 알림 투영 원점으로 사용
* @date 2026-10-06
*/
#include "MetropiaInteractionNoticeWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionIconComponent.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"

void UMetropiaInteractionNoticeWidget::InitializeNotice(AActor* InTargetActor, const FText& InText,
	const FMetropiaInteractionNoticeEffectRow& InEffect, bool bInFixedToScreen)
{
	TargetActor = InTargetActor;
	NoticeText = InText;
	Effect = InEffect;
	bFixedToScreen = bInFixedToScreen;
}

TSharedRef<SWidget> UMetropiaInteractionNoticeWidget::RebuildWidget()
{
	if (!NoticeTextBlock)
	{
		NoticeTextBlock = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("NoticeTextBlock")));
		if (!NoticeTextBlock)
		{
			// WBP를 사용하지 않는 월드 추적 알림의 기존 텍스트 전용 경로다.
			NoticeTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NoticeText"));
			WidgetTree->RootWidget = NoticeTextBlock;
		}
	}
	FSlateFontInfo TextFont = Effect.Font;
	if (!TextFont.FontObject)
	{
		TextFont = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Effect.FontSize);
	}
	TextFont.Size = Effect.FontSize;
	NoticeTextBlock->SetFont(TextFont);
	NoticeTextBlock->SetText(NoticeText);
	NoticeTextBlock->SetColorAndOpacity(FSlateColor(Effect.TextColor));
	NoticeTextBlock->SetJustification(ETextJustify::Center);
	NoticeTextBlock->SetShadowOffset(FVector2D(1.f, 1.f));
	NoticeTextBlock->SetShadowColorAndOpacity(FLinearColor::Black);
	return Super::RebuildWidget();
}

void UMetropiaInteractionNoticeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (bFixedToScreen)
	{
		// 상단 중앙 배치는 WBP에 저장하고 배경과 글자에 같은 오프셋을 적용한다.
		SetRenderTranslation(Effect.ScreenOffset);
	}
	else
	{
		SetAlignmentInViewport(FVector2D(0.5f, 1.f));
	}
	StartTime = GetWorld()->GetTimeSeconds();
	GetWorld()->GetTimerManager().SetTimer(LifetimeTimer, this,
		&ThisClass::FinishNotice, Effect.Duration, false);
	UpdateNotice();
}

void UMetropiaInteractionNoticeWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LifetimeTimer);
	}
	Super::NativeDestruct();
}

void UMetropiaInteractionNoticeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateNotice();
}

void UMetropiaInteractionNoticeWidget::UpdateNotice()
{
	AActor* Target = TargetActor.Get();
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(Target) || Target->IsActorBeingDestroyed() || !IsValid(PlayerController))
	{
		FinishNotice();
		return;
	}
	const float Elapsed = static_cast<float>(GetWorld()->GetTimeSeconds() - StartTime);
	if (Elapsed >= Effect.Duration)
	{
		FinishNotice();
		return;
	}
	if (bFixedToScreen)
	{
		if (IsValid(NoticeTextBlock))
		{
			NoticeTextBlock->SetRenderOpacity(CalculateOpacity(Elapsed));
		}
		return;
	}
	// 부모 액터의 위치를 원점으로 DT의 로컬 오프셋만 적용한다.
	// [261006] 아이콘 컴포넌트가 있으면 DT_InteractionData의 기준점 오프셋이 적용된 그 위치를 원점으로 쓴다.
	FVector Origin = Target->GetActorLocation();
	if (const UMetropiaInteractionIconComponent* AnchorIcon =
		Target->FindComponentByClass<UMetropiaInteractionIconComponent>())
	{
		Origin = AnchorIcon->GetAnchorWorldLocation();
	}
	const FVector WorldPosition = Origin + Target->GetActorTransform().TransformVector(Effect.LocalWorldOffset);
	FVector2D ScreenPosition;
	if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
		PlayerController, WorldPosition, ScreenPosition, true))
	{
		// 투영 함수가 DPI를 제거했으므로 SetPositionInViewport에서 중복 보정하지 않는다.
		SetPositionInViewport(ScreenPosition + Effect.ScreenOffset, false);
		SetRenderOpacity(CalculateOpacity(Elapsed));
	}
	else
	{
		// 카메라 뒤에서는 투명하게 두고 수명과 Tick은 계속 진행한다.
		SetRenderOpacity(0.f);
	}
}

float UMetropiaInteractionNoticeWidget::CalculateOpacity(float Elapsed) const
{
	return CalculateEffectOpacity(Effect, Elapsed);
}

float UMetropiaInteractionNoticeWidget::CalculateEffectOpacity(
	const FMetropiaInteractionNoticeEffectRow& Effect, float Elapsed)
{
	float Opacity = 1.f;
	if (Effect.bBlink)
	{
		if (Effect.FadeInTime + Effect.FadeOutTime <= UE_SMALL_NUMBER)
		{
			return Effect.BlinkInterval > UE_SMALL_NUMBER &&
				FMath::Fmod(Elapsed, Effect.BlinkInterval * 2.f) >= Effect.BlinkInterval ? 0.f : 1.f;
		}
		const float Cycle = Effect.FadeInTime + Effect.FadeOutTime + Effect.BlinkInterval;
		if (Cycle > UE_SMALL_NUMBER)
		{
			const float Phase = FMath::Fmod(Elapsed, Cycle);
			if (Effect.FadeInTime > 0.f && Phase < Effect.FadeInTime)
			{
				Opacity = Phase / Effect.FadeInTime;
			}
			else if (Effect.FadeOutTime > 0.f && Phase < Effect.FadeInTime + Effect.FadeOutTime)
			{
				Opacity = 1.f - (Phase - Effect.FadeInTime) / Effect.FadeOutTime;
			}
			else
			{
				Opacity = 0.f;
			}
		}
	}
	else if (Effect.FadeInTime > 0.f)
	{
		Opacity = FMath::Clamp(Elapsed / Effect.FadeInTime, 0.f, 1.f);
	}
	// 반복 주기의 중간에 수명이 끝나도 부드럽게 사라진다.
	if (Effect.FadeOutTime > 0.f)
	{
		Opacity = FMath::Min(Opacity, FMath::Clamp(
			(Effect.Duration - Elapsed) / Effect.FadeOutTime, 0.f, 1.f));
	}
	return FMath::Clamp(Opacity, 0.f, 1.f);
}

void UMetropiaInteractionNoticeWidget::FinishNotice()
{
	RemoveFromParent();
}
