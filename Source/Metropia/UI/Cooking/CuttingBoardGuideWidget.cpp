/*
* [261013] 검정 브러시와 점등 틴트의 색상 곱셈을 막도록 배경 브러시를 흰색으로 초기화
* [261013] 템플릿 위젯 연결 및 노란 점등 후 원래 색상 복귀 구현
* @date 2026-10-13
*/
#include "CuttingBoardGuideWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

UCuttingBoardGuideWidget::UCuttingBoardGuideWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Text = NSLOCTEXT("Cooking", "CuttingBoardGuide", "연타");
}

TSharedRef<SWidget> UCuttingBoardGuideWidget::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ResolveGuideWidgets();
	SynchronizeProperties();
	return Widget;
}

void UCuttingBoardGuideWidget::ResolveGuideWidgets()
{
	if (!IsValid(WidgetTree))
	{
		return;
	}

	WidgetTree->ForEachWidget([this](UWidget* Widget)
	{
		if (!IsValid(BackgroundBorder))
		{
			BackgroundBorder = Cast<UBorder>(Widget);
		}
		if (!IsValid(LabelText))
		{
			LabelText = Cast<UTextBlock>(Widget);
		}
	});
}

void UCuttingBoardGuideWidget::SynchronizeProperties()
{
	ResolveGuideWidgets();
	Super::SynchronizeProperties();
	if (IsValid(BackgroundBorder))
	{
		// Slate는 브러시 색과 BrushColor를 곱하므로 배경색은 BrushColor에서만 적용한다.
		BackgroundBorder->SetBrush(FSlateColorBrush(FLinearColor::White));
	}
	const float FlashAmount = FlashElapsedSeconds < 0.f ? 0.f
		: 1.f - FMath::Clamp(FlashElapsedSeconds / FMath::Max(FlashDuration, 0.01f), 0.f, 1.f);
	ApplyFlashColor(FlashAmount);
}

void UCuttingBoardGuideWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ResetInteractionFlash();
}

void UCuttingBoardGuideWidget::NativeDestruct()
{
	ResetInteractionFlash();
	Super::NativeDestruct();
}

void UCuttingBoardGuideWidget::PlayInteractionFlash()
{
	ResolveGuideWidgets();
	// 연타 중 새 입력이 들어오면 점등을 처음부터 다시 재생한다.
	FlashElapsedSeconds = 0.f;
	ApplyFlashColor(1.f);
}

void UCuttingBoardGuideWidget::ResetInteractionFlash()
{
	FlashElapsedSeconds = -1.f;
	ApplyFlashColor(0.f);
}

void UCuttingBoardGuideWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (FlashElapsedSeconds < 0.f)
	{
		return;
	}

	FlashElapsedSeconds += InDeltaTime;
	const float Duration = FMath::Max(FlashDuration, 0.01f);
	if (FlashElapsedSeconds >= Duration)
	{
		ResetInteractionFlash();
		return;
	}
	ApplyFlashColor(1.f - FlashElapsedSeconds / Duration);
}

void UCuttingBoardGuideWidget::ApplyFlashColor(float FlashAmount)
{
	if (IsValid(BackgroundBorder))
	{
		BackgroundBorder->SetBrushColor(FMath::Lerp(NormalBackgroundColor, FlashBackgroundColor, FlashAmount));
	}
	if (IsValid(LabelText))
	{
		LabelText->SetColorAndOpacity(FSlateColor(FMath::Lerp(NormalTextColor, FlashTextColor, FlashAmount)));
	}
}
