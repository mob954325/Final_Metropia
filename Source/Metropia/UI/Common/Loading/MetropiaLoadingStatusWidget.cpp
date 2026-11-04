/*
* [261103] 로딩 중/완료 구성 전환과 완료 후 반복 애니메이션 재생 추가
* @date 2026-11-03
*/
#include "MetropiaLoadingStatusWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"

void UMetropiaLoadingStatusWidget::ShowLoading(const FText& InStatusText)
{
	if (LoadingSprite)
	{
		SpriteImage->SetBrushFromTexture(LoadingSprite);
	}
	StatusText->SetText(InStatusText);
	LoadingThrobber->SetVisibility(ESlateVisibility::HitTestInvisible);
	ContinueIcon->SetVisibility(ESlateVisibility::Collapsed);
}

void UMetropiaLoadingStatusWidget::ShowCompleted(const FText& InStatusText)
{
	if (CompletedSprite)
	{
		SpriteImage->SetBrushFromTexture(CompletedSprite);
	}
	StatusText->SetText(InStatusText);
	LoadingThrobber->SetVisibility(ESlateVisibility::Collapsed);
	ContinueIcon->SetVisibility(ESlateVisibility::HitTestInvisible);

	// 루프 횟수 0은 무한 반복.
	PlayAnimation(Anim_SpriteSway, 0.f, 0);
	PlayAnimation(Anim_ContinueBlink, 0.f, 0);
}
