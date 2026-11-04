/*
* [261103] 로딩 완료 후 최소 표시 시간이 지나면 완료 구성으로 전환하고 클릭 시 MoviePlayer 종료
* @date 2026-11-03
*/
#include "MetropiaLoadingWidget.h"

#include "Components/TextBlock.h"
#include "MetropiaLoadingStatusWidget.h"
#include "MoviePlayer.h"

void UMetropiaLoadingWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 아무 곳이나 클릭을 받기 위해 루트가 히트 테스트를 받는다.
	SetVisibility(ESlateVisibility::Visible);
}

void UMetropiaLoadingWidget::SetupLoading(const FText& InTipText, const FText& InStatusText, const FText& InCompletedStatusText, float InMinLoadingStateDuration)
{
	TipText->SetText(InTipText);
	WBP_LoadingStatus->ShowLoading(InStatusText);

	CompletedStatusText = InCompletedStatusText;
	MinLoadingStateDuration = InMinLoadingStateDuration;
	LoadingStartTime = FPlatformTime::Seconds();
	bLoadingFinished = false;
	bShowingCompleted = false;
}

void UMetropiaLoadingWidget::NotifyLoadingFinished()
{
	bLoadingFinished = true;
}

void UMetropiaLoadingWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 로딩 중에는 Slate 로딩 스레드에서 틱된다. 구성 변경과 애니메이션은 게임 스레드로 돌아온 뒤에만 한다.
	if (!IsInGameThread() || !bLoadingFinished || bShowingCompleted)
	{
		return;
	}

	if (FPlatformTime::Seconds() - LoadingStartTime < MinLoadingStateDuration)
	{
		return;
	}

	bShowingCompleted = true;
	WBP_LoadingStatus->ShowCompleted(CompletedStatusText);
}

FReply UMetropiaLoadingWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bShowingCompleted)
	{
		GetMoviePlayer()->StopMovie();
	}

	// 완료 전 클릭도 소비해 MoviePlayer 기본 스킵 처리로 넘어가지 않게 한다.
	return FReply::Handled();
}
