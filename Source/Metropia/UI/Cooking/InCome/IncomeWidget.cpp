/*
* [261103] 소지금 감소 시 증가와 같은 연출을 LossColor(빨강)/"-N" 문구/LossSoundId로 재생
*/
/*
* [261001] 미니게임 시작 상태에 따라 편집 가능한 라벨 문구 적용
* @date 2026-10-01
* [260922] WBP_IncomeWidget C++ 부모 클래스 신규 작성: Is Variable 컴포넌트 BindWidget 노출
* [260922] SetMoneyText 추가: Controller가 값을 넣어주면 표시만 하는 View 전용 함수
*/

#include "IncomeWidget.h"

#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Animation/WidgetAnimation.h"
#include "Animation/MovieScene2DTransformTrack.h"
#include "Animation/MovieScene2DTransformSection.h"
#include "MovieScene.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

namespace IncomeFeedback
{
	constexpr int32 FramesPerSecond = 1000;
	constexpr float CountDelay = 0.1f;
	constexpr float CountDuration = 0.4f;
	constexpr float PulseDuration = 0.2f;
	constexpr float Lifetime = 0.8f;

	UWidgetAnimation* MakeAnimation(UUserWidget* Owner, UWidget* Widget, FName Name, float Duration)
	{
		UWidgetAnimation* Animation = NewObject<UWidgetAnimation>(Owner, Name, RF_Transient);
		Animation->MovieScene = NewObject<UMovieScene>(Animation, NAME_None, RF_Transient);
		Animation->MovieScene->SetTickResolutionDirectly(FFrameRate(FramesPerSecond, 1));
		Animation->MovieScene->SetPlaybackRange(0, FMath::RoundToInt(Duration * FramesPerSecond));
		const FGuid Id = Animation->MovieScene->AddPossessable(Widget->GetName(), Widget->GetClass());
		Animation->BindPossessableObject(Id, *Widget, Owner);
		return Animation;
	}

	void Key(FMovieSceneFloatChannel& Channel, float Time, float Value)
	{
		Channel.AddLinearKey(FFrameNumber(FMath::RoundToInt(Time * FramesPerSecond)), Value);
	}

	FMovieSceneFloatChannel& Opacity(UWidgetAnimation* Animation)
	{
		UMovieSceneFloatTrack* Track = Animation->MovieScene->AddTrack<UMovieSceneFloatTrack>(Animation->AnimationBindings[0].AnimationGuid);
		Track->SetPropertyNameAndPath(TEXT("RenderOpacity"), TEXT("RenderOpacity"));
		UMovieSceneFloatSection* Section = CastChecked<UMovieSceneFloatSection>(Track->CreateNewSection());
		Section->SetRange(TRange<FFrameNumber>::All());
		Section->EvalOptions.CompletionMode = EMovieSceneCompletionMode::KeepState;
		Track->AddSection(*Section);
		return Section->GetChannel();
	}

	UMovieScene2DTransformSection* Transform(UWidgetAnimation* Animation, EMovieScene2DTransformChannel Mask)
	{
		UMovieScene2DTransformTrack* Track = Animation->MovieScene->AddTrack<UMovieScene2DTransformTrack>(Animation->AnimationBindings[0].AnimationGuid);
		Track->SetPropertyNameAndPath(TEXT("RenderTransform"), TEXT("RenderTransform"));
		UMovieScene2DTransformSection* Section = CastChecked<UMovieScene2DTransformSection>(Track->CreateNewSection());
		Section->SetRange(TRange<FFrameNumber>::All());
		Section->EvalOptions.CompletionMode = EMovieSceneCompletionMode::KeepState;
		Section->SetMask(Mask);
		Track->AddSection(*Section);
		return Section;
	}
}

void UIncomeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureFeedbackWidgets();
	if (bHasMoney)
	{
		FinishFeedback();
	}
}

void UIncomeWidget::EnsureFeedbackWidgets()
{
	if (!Text_Value || !WidgetTree || FeedbackCanvas)
	{
		return;
	}
	UCanvasPanel* Root = Cast<UCanvasPanel>(WidgetTree->FindWidget(TEXT("CanvasPanel_Root")));
	if (!Root)
	{
		return;
	}
	DefaultValueColor = Text_Value->GetColorAndOpacity();
	DefaultValueTransform = Text_Value->GetRenderTransform();
	DefaultValuePivot = Text_Value->GetRenderTransformPivot();
	bAppearanceCaptured = true;

	FeedbackCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas_IncomeFeedback"));
	FeedbackCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* LayerSlot = Root->AddChildToCanvas(FeedbackCanvas);
	LayerSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	LayerSlot->SetOffsets(FMargin(0.f));
	LayerSlot->SetZOrder(100);

	Text_Gain = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_IncomeGain"));
	Text_Gain->SetFont(Text_Value->GetFont());
	Text_Gain->SetColorAndOpacity(GainColor);
	Text_Gain->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.65f));
	Text_Gain->SetShadowOffset(FVector2D(1.f, 1.f));
	Text_Gain->SetRenderTransformPivot(FVector2D(0.5f));
	Text_Gain->SetRenderOpacity(0.f);
	UCanvasPanelSlot* GainSlot = FeedbackCanvas->AddChildToCanvas(Text_Gain);
	GainSlot->SetAutoSize(true);
	GainSlot->SetAlignment(FVector2D(0.5f, 0.f));

	Text_Sparkle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_IncomeSparkle"));
	Text_Sparkle->SetText(FText::FromString(TEXT("✦")));
	Text_Sparkle->SetColorAndOpacity(GainColor);
	Text_Sparkle->SetRenderTransformPivot(FVector2D(0.5f));
	Text_Sparkle->SetRenderOpacity(0.f);
	UCanvasPanelSlot* SparkleSlot = FeedbackCanvas->AddChildToCanvas(Text_Sparkle);
	SparkleSlot->SetAutoSize(true);
	SparkleSlot->SetAlignment(FVector2D(0.5f));

	using namespace IncomeFeedback;
	Animation_Gain = MakeAnimation(this, Text_Gain, TEXT("Anim_IncomeGain"), Lifetime);
	FMovieSceneFloatChannel& GainOpacity = Opacity(Animation_Gain);
	for (const FVector2D& Point : {FVector2D(0, 0), FVector2D(.05, 0), FVector2D(.08, 1), FVector2D(.30, 1), FVector2D(.80, 0)})
	{
		Key(GainOpacity, Point.X, Point.Y);
	}
	UMovieScene2DTransformSection* GainTransform = Transform(Animation_Gain,
		EMovieScene2DTransformChannel::Scale | EMovieScene2DTransformChannel::TranslationY);
	for (FMovieSceneFloatChannel& Scale : GainTransform->Scale)
	{
		Key(Scale, 0.f, .7f); Key(Scale, .05f, .7f); Key(Scale, .15f, 1.15f); Key(Scale, .25f, 1.f); Key(Scale, Lifetime, 1.f);
	}
	Key(GainTransform->Translation[1], 0.f, 0.f);
	Key(GainTransform->Translation[1], .15f, 0.f);
	Key(GainTransform->Translation[1], Lifetime, -28.f);

	Animation_Sparkle = MakeAnimation(this, Text_Sparkle, TEXT("Anim_IncomeSparkle"), .25f);
	FMovieSceneFloatChannel& SparkleOpacity = Opacity(Animation_Sparkle);
	Key(SparkleOpacity, 0.f, 0.f); Key(SparkleOpacity, .05f, 1.f); Key(SparkleOpacity, .25f, 0.f);
	UMovieScene2DTransformSection* SparkleTransform = Transform(Animation_Sparkle, EMovieScene2DTransformChannel::Scale);
	for (FMovieSceneFloatChannel& Scale : SparkleTransform->Scale)
	{
		Key(Scale, 0.f, .5f); Key(Scale, .10f, 1.f); Key(Scale, .25f, .7f);
	}

	Animation_ValuePulse = MakeAnimation(this, Text_Value, TEXT("Anim_IncomeValuePulse"), PulseDuration);
	UMovieScene2DTransformSection* Pulse = Transform(Animation_ValuePulse, EMovieScene2DTransformChannel::Scale);
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		const float OriginalScale = DefaultValueTransform.Scale[Axis];
		Key(Pulse->Scale[Axis], 0.f, OriginalScale);
		Key(Pulse->Scale[Axis], .08f, OriginalScale * 1.15f);
		Key(Pulse->Scale[Axis], PulseDuration, OriginalScale);
	}
}

void UIncomeWidget::UpdateFeedbackPosition()
{
	if (!FeedbackCanvas || !Text_Value)
	{
		return;
	}
	const FGeometry& ValueGeometry = Text_Value->GetCachedGeometry();
	const FGeometry& LayerGeometry = FeedbackCanvas->GetCachedGeometry();
	const FVector2D ValueSize = ValueGeometry.GetLocalSize();
	// The existing label sits above the number. Start below it to keep that label readable,
	// then rise toward the number only as the popup fades out.
	const FVector2D BelowValue = LayerGeometry.AbsoluteToLocal(ValueGeometry.LocalToAbsolute(FVector2D(ValueSize.X * .5f, ValueSize.Y + 6.f)));
	const FVector2D BesideValue = LayerGeometry.AbsoluteToLocal(ValueGeometry.LocalToAbsolute(FVector2D(ValueSize.X + 8.f, 0.f)));
	CastChecked<UCanvasPanelSlot>(Text_Gain->Slot)->SetPosition(BelowValue);
	CastChecked<UCanvasPanelSlot>(Text_Sparkle->Slot)->SetPosition(BesideValue);
}

void UIncomeWidget::DisplayAmount()
{
	if (Text_Value)
	{
		Text_Value->SetText(FText::Format(NSLOCTEXT("CookingIncome", "MoneyFormat", "{0}"),
			FText::AsNumber(static_cast<int64>(FMath::RoundToDouble(DisplayedMoney)))));
	}
}

void UIncomeWidget::SetMoneyAmount(int32 Amount, bool bInMiniGameStarted, int32 Delta)
{
	EnsureFeedbackWidgets();
	const bool bReward = bHasMoney && bMiniGameStarted && bInMiniGameStarted && Delta > 0 && Amount > TargetMoney;
	// A deduction (e.g. the shop wall change) happens outside a round, so it ignores the mini-game state.
	const bool bDeduction = bHasMoney && Delta < 0 && Amount < TargetMoney;
	if (bHasMoney && bMiniGameStarted == bInMiniGameStarted && Amount == TargetMoney)
	{
		return; // Repeated refreshes must not restart or cancel an in-flight reward.
	}
	bMiniGameStarted = bInMiniGameStarted;
	bHasMoney = true;
	TargetMoney = Amount;
	UpdateLabel();
	if (!(bReward || bDeduction) || !Text_Gain)
	{
		FinishFeedback();
		return;
	}
	// This is display-only: never add Delta to a balance, or to the interpolation target.
	bDeductionFeedback = bDeduction;
	ActiveFeedbackColor = bDeduction ? LossColor : GainColor;
	CountStartMoney = DisplayedMoney;
	FeedbackElapsed = 0.f;
	bCountCompleted = false;
	bFeedbackPlaying = true;
	StopAnimation(Animation_Gain);
	StopAnimation(Animation_Sparkle);
	StopAnimation(Animation_ValuePulse);
	FlushAnimations();
	RestoreValueAppearance();
	Text_Value->SetRenderTransformPivot(FVector2D(.5f));
	Text_Value->SetColorAndOpacity(ActiveFeedbackColor);
	Text_Gain->SetColorAndOpacity(ActiveFeedbackColor);
	Text_Sparkle->SetColorAndOpacity(ActiveFeedbackColor);
	const int64 AbsDelta = FMath::Abs(static_cast<int64>(Delta));
	Text_Gain->SetText(bDeduction
		? FText::Format(NSLOCTEXT("CookingIncome", "LossFormat", "-{0}"), FText::AsNumber(AbsDelta))
		: FText::Format(NSLOCTEXT("CookingIncome", "GainFormat", "+{0}"), FText::AsNumber(AbsDelta)));
	Text_Gain->SetRenderOpacity(0.f);
	Text_Gain->SetRenderTransform(FWidgetTransform());
	UpdateFeedbackPosition();
	PlayAnimation(Animation_Gain);
	PlayAnimation(Animation_Sparkle);
}

void UIncomeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bFeedbackPlaying)
	{
		return;
	}
	using namespace IncomeFeedback;
	FeedbackElapsed += FMath::Max(0.f, InDeltaTime);
	UpdateFeedbackPosition();
	const double Alpha = FMath::Clamp(static_cast<double>((FeedbackElapsed - CountDelay) / CountDuration), 0.0, 1.0);
	DisplayedMoney = FMath::Lerp(CountStartMoney, static_cast<double>(TargetMoney), 1.0 - FMath::Square(1.0 - Alpha));
	DisplayAmount();
	if (Alpha >= 1.0 && !bCountCompleted)
	{
		bCountCompleted = true;
		DisplayedMoney = TargetMoney;
		DisplayAmount();
		PlayAnimation(Animation_ValuePulse);
		const FName SoundId = bDeductionFeedback ? LossSoundId : CompletionSoundId;
		if (!SoundId.IsNone() && GetWorld() && !IsDesignTime())
		{
			UMetropiaSoundFunctionLibrary::PlaySFX(this, SoundId, FVector::ZeroVector, .55f);
		}
	}
	if (bCountCompleted)
	{
		const float Fade = FMath::Clamp((FeedbackElapsed - CountDelay - CountDuration) / PulseDuration, 0.f, 1.f);
		Text_Value->SetColorAndOpacity(FMath::Lerp(ActiveFeedbackColor, DefaultValueColor.GetSpecifiedColor(), Fade));
	}
	if (FeedbackElapsed >= Lifetime)
	{
		FinishFeedback();
	}
}

void UIncomeWidget::RestoreValueAppearance()
{
	if (Text_Value && bAppearanceCaptured)
	{
		Text_Value->SetColorAndOpacity(DefaultValueColor);
		Text_Value->SetRenderTransform(DefaultValueTransform);
		Text_Value->SetRenderTransformPivot(DefaultValuePivot);
	}
}

void UIncomeWidget::FinishFeedback()
{
	bFeedbackPlaying = false;
	bCountCompleted = false;
	for (UWidgetAnimation* Animation : {Animation_Gain.Get(), Animation_Sparkle.Get(), Animation_ValuePulse.Get()})
	{
		if (Animation) StopAnimation(Animation);
	}
	FlushAnimations();
	RestoreValueAppearance();
	if (Text_Gain) Text_Gain->SetRenderOpacity(0.f);
	if (Text_Sparkle) Text_Sparkle->SetRenderOpacity(0.f);
	if (bHasMoney)
	{
		DisplayedMoney = TargetMoney;
		DisplayAmount();
	}
}

void UIncomeWidget::NativeDestruct()
{
	FinishFeedback();
	Super::NativeDestruct();
}

void UIncomeWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	UpdateLabel();
}

void UIncomeWidget::SetMoneyText(const FText& InText, bool bInMiniGameStarted)
{
	FinishFeedback();
	bHasMoney = false;
	bMiniGameStarted = bInMiniGameStarted;
	UpdateLabel();

	if (Text_Value)
	{
		Text_Value->SetText(InText);
	}
}

void UIncomeWidget::UpdateLabel()
{
	if (Text_Label)
	{
		Text_Label->SetText(bMiniGameStarted ? AfterMiniGameLabel : BeforeMiniGameLabel);
	}
}
