/*
* [261104] DT ScreenOffset으로 안내 배경과 글자를 함께 이동
* @date 2026-11-04
*/
/*
* [261104] 안내 박스의 배경을 유지하고 문구 색상/폰트/깜빡임/수명을 DT로 적용
* @date 2026-11-04
*/
/*
* [261026] 지하철 호출 안내를 같은 박스에 띄우는 문구 전용 모드 추가(KAN-1057)
* @date 2026-10-26
* [261014] WBP 디자이너 배치로 전환하고 바인딩된 텍스트·이미지 상태만 갱신
* @date 2026-10-14
* [261013] 탈출 타이머 v2 배치, 고정 숫자 폭, 단계별 색과 도착 페이드 구현
* @date 2026-10-13
*/
#include "MetropiaEscapeTimerWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Metropia/Actor/BattleBoard/MetropiaExitCallButtonActor.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionNoticeWidget.h"
#include "Styling/CoreStyle.h"

UMetropiaEscapeTimerWidget::UMetropiaEscapeTimerWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(false);
}

void UMetropiaEscapeTimerWidget::StartCountdown(AMetropiaExitCallButtonActor* CallActor)
{
	SetRenderTranslation(FVector2D::ZeroVector);
	bNoticeActive = false;
	NoticeTarget.Reset();
	if (IsValid(Txt_Sub)) Txt_Sub->SetRenderOpacity(1.f);
	SourceCallActor = CallActor;
	bCounting = true;
	bArrived = false;
	bDanger = false;
	DangerBlend = 0.f;
	SetRenderOpacity(1.f);
	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetTimerRowVisible(true);
	UpdateDangerBlend(0.f);
	if (IsValid(CallActor))
	{
		UpdateCountdown(CallActor->GetExitCallRemainingTime(), CallActor->HasExitCallTimeLimit());
	}
}

void UMetropiaEscapeTimerWidget::StartMessage(const FText& Message)
{
	SetRenderTranslation(FVector2D::ZeroVector);
	bNoticeActive = false;
	NoticeTarget.Reset();
	if (IsValid(Txt_Sub)) Txt_Sub->SetRenderOpacity(1.f);
	SourceCallActor.Reset();
	bCounting = false;
	bArrived = false;
	bDanger = false;
	DangerBlend = 0.f;
	SetRenderOpacity(1.f);
	SetVisibility(ESlateVisibility::HitTestInvisible);
	// 남은 시간이 없는 호출이라 숫자 줄은 숨기고 안내 박스만 쓴다.
	SetTimerRowVisible(false);
	UpdateDangerBlend(0.f);
	if (IsValid(Txt_Sub))
	{
		Txt_Sub->SetText(Message);
		Txt_Sub->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(FColor(235, 235, 230))));
	}
}

void UMetropiaEscapeTimerWidget::StartNotice(AActor* TargetActor, const FText& Message,
	const FMetropiaInteractionNoticeEffectRow& Effect)
{
	StartMessage(Message);
	NoticeTarget = TargetActor;
	NoticeEffect = Effect;
	// WBP의 상단 중앙 배치를 기준으로 배경과 글자 전체에 같은 화면 오프셋을 적용한다.
	SetRenderTranslation(Effect.ScreenOffset);
	bNoticeActive = true;
	NoticeStartTime = GetWorld()->GetTimeSeconds();
	if (IsValid(Txt_Sub))
	{
		FSlateFontInfo Font = Effect.Font;
		if (!Font.FontObject)
		{
			Font = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Effect.FontSize);
		}
		Font.Size = Effect.FontSize;
		Txt_Sub->SetFont(Font);
		Txt_Sub->SetColorAndOpacity(FSlateColor(Effect.TextColor));
		Txt_Sub->SetRenderOpacity(UMetropiaInteractionNoticeWidget::CalculateEffectOpacity(Effect, 0.f));
	}
}

void UMetropiaEscapeTimerWidget::SetTimerRowVisible(bool bVisible)
{
	const ESlateVisibility RowVisibility = bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (IsValid(Txt_Timer)) Txt_Timer->SetVisibility(RowVisibility);
	if (IsValid(Img_Band)) Img_Band->SetVisibility(RowVisibility);
	if (IsValid(Img_BandDanger)) Img_BandDanger->SetVisibility(RowVisibility);
}

void UMetropiaEscapeTimerWidget::UpdateDigits(const FString& Value, const FLinearColor& Color)
{
	if (LastTimerValue == Value && LastTimerColor == Color)
	{
		return;
	}
	if (IsValid(Txt_Timer))
	{
		Txt_Timer->SetText(FText::FromString(Value));
		Txt_Timer->SetColorAndOpacity(FSlateColor(Color));
	}
	LastTimerValue = Value;
	LastTimerColor = Color;
}

void UMetropiaEscapeTimerWidget::UpdateCountdown(double RemainingSeconds, bool bTimed)
{
	const int64 Centiseconds = FMath::FloorToInt64(FMath::Clamp(RemainingSeconds, 0.0, 5999.99) * 100.0);
	const FLinearColor Amber = FLinearColor::FromSRGBColor(FColor(226, 160, 18));
	const FLinearColor Red = FLinearColor::FromSRGBColor(FColor(229, 53, 43));
	bDanger = bTimed && RemainingSeconds <= 10.0;
	const FLinearColor Color = bDanger ? Red : bTimed && RemainingSeconds <= 30.0 ? Amber : FLinearColor::White;
	UpdateDigits(bTimed ? FString::Printf(TEXT("%02lld : %02lld : %02lld"), Centiseconds / 6000,
		(Centiseconds / 100) % 60, Centiseconds % 100) : TEXT("-- : -- : --"), Color);
	if (IsValid(Txt_Sub))
	{
		Txt_Sub->SetText(NSLOCTEXT("MetropiaEscapeTimer", "Waiting", "엘리베이터가 오고 있습니다"));
		Txt_Sub->SetColorAndOpacity(FSlateColor(bDanger ? Red : FLinearColor::FromSRGBColor(FColor(235, 235, 230))));
	}
}

void UMetropiaEscapeTimerWidget::UpdateDangerBlend(float DeltaSeconds)
{
	DangerBlend = FMath::FInterpConstantTo(DangerBlend, bDanger ? 1.f : 0.f, DeltaSeconds, 1.f / 0.15f);
	if (IsValid(Img_Band)) Img_Band->SetRenderOpacity(1.f - DangerBlend);
	if (IsValid(Img_BandDanger)) Img_BandDanger->SetRenderOpacity(DangerBlend);
	if (IsValid(Img_SubBanner)) Img_SubBanner->SetRenderOpacity(1.f - DangerBlend);
	if (IsValid(Img_SubBannerDanger)) Img_SubBannerDanger->SetRenderOpacity(DangerBlend);
}

void UMetropiaEscapeTimerWidget::ShowArrival()
{
	ShowArrivalMessage(NSLOCTEXT("MetropiaEscapeTimer", "Arrived", "엘리베이터가 도착했습니다"));
}

void UMetropiaEscapeTimerWidget::ShowArrivalMessage(const FText& Message)
{
	if (bArrived || !GetWorld()) return;
	bCounting = false;
	bArrived = true;
	bDanger = false;
	ArrivalTime = GetWorld()->GetTimeSeconds();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetRenderOpacity(1.f);
	const FLinearColor Green = FLinearColor::FromSRGBColor(FColor(79, 194, 116));
	UpdateDigits(TEXT("00 : 00 : 00"), Green);
	if (IsValid(Txt_Sub))
	{
		Txt_Sub->SetText(Message);
		Txt_Sub->SetColorAndOpacity(FSlateColor(Green));
	}
}

void UMetropiaEscapeTimerWidget::CancelCountdown()
{
	bNoticeActive = false;
	NoticeTarget.Reset();
	bCounting = false;
	bArrived = false;
	SourceCallActor.Reset();
	SetVisibility(ESlateVisibility::Collapsed);
	RemoveFromParent();
}

void UMetropiaEscapeTimerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bNoticeActive)
	{
		const float Elapsed = static_cast<float>(GetWorld()->GetTimeSeconds() - NoticeStartTime);
		if (!NoticeTarget.IsValid() || NoticeTarget->IsActorBeingDestroyed() || Elapsed >= NoticeEffect.Duration)
		{
			CancelCountdown();
			return;
		}
		if (IsValid(Txt_Sub))
		{
			Txt_Sub->SetRenderOpacity(
				UMetropiaInteractionNoticeWidget::CalculateEffectOpacity(NoticeEffect, Elapsed));
		}
		return;
	}
	if (bCounting)
	{
		AMetropiaExitCallButtonActor* CallActor = SourceCallActor.Get();
		if (!IsValid(CallActor))
		{
			CancelCountdown();
			return;
		}
		// 게임 시계를 읽어 프레임 간격 오차가 남은 시간에 누적되지 않게 한다.
		UpdateCountdown(CallActor->GetExitCallRemainingTime(), CallActor->HasExitCallTimeLimit());
	}
	UpdateDangerBlend(InDeltaTime);
	if (bArrived && GetWorld())
	{
		const double Elapsed = GetWorld()->GetTimeSeconds() - ArrivalTime;
		if (Elapsed >= 2.1)
		{
			CancelCountdown();
		}
		else if (Elapsed > 1.5)
		{
			const float Alpha = static_cast<float>((Elapsed - 1.5) / 0.6);
			SetRenderOpacity(1.f - FMath::SmoothStep(0.f, 1.f, Alpha));
		}
	}
}
