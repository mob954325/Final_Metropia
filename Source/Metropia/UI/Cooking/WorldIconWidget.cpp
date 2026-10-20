/*
* [261020] Slate 구성 완료 시 팝업 재생 및 화면 구성 전 조기 재생 방지
* @date 2026-10-20
*/

/*
* [261020] 디자이너에 저장한 감정 아이콘 팝업 애니메이션 재생
* @date 2026-10-20
*/

#include "WorldIconWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"

void UWorldIconWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Screen 위젯 컴포넌트가 실제 화면에 붙어 Slate 구성을 마친 뒤 시작한다.
	PlayPopupAnimation();
}

void UWorldIconWidget::SetIcon(UTexture2D* InTexture)
{
	if (IconImage)
	{
		IconImage->SetBrushFromTexture(InTexture, false);
	}
}

void UWorldIconWidget::PlayPopupAnimation()
{
	if (IsValid(Popup) && GetCachedWidget().IsValid())
	{
		StopAnimation(Popup);
		PlayAnimation(Popup, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
	}
}
