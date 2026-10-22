/*
* [261019] 키 이미지와 문장을 입력받아 표시하는 공용 상호작용 안내 위젯 구현
* [261019] 외부 호출로 WBP의 위젯 애니메이션(Anim_Flash)을 재생해 점멸시키는 PlayFlash 구현
* [261020] StopFlash 구현, 점멸이 끝나면 평소 모습으로 복원
* @date 2026-10-20
*/

#include "MetropiaInteractionActionWidget.h"

#include "Animation/WidgetAnimation.h"
#include "CommonActionWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UMetropiaInteractionActionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshAction();
}

void UMetropiaInteractionActionWidget::PlayFlash()
{
	if (!IsValid(Anim_Flash))
	{
		return;
	}

	// 재생 중에 다시 호출하면 처음부터 다시 재생한다. 멈추거나 끝나면 애니메이션 전의 모습으로 복원한다.
	PlayAnimation(Anim_Flash, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, true);
}

void UMetropiaInteractionActionWidget::StopFlash()
{
	if (IsValid(Anim_Flash))
	{
		StopAnimation(Anim_Flash);
	}
}

float UMetropiaInteractionActionWidget::GetFlashDuration() const
{
	return IsValid(Anim_Flash) ? Anim_Flash->GetEndTime() - Anim_Flash->GetStartTime() : 0.f;
}

void UMetropiaInteractionActionWidget::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	RefreshAction();
}

void UMetropiaInteractionActionWidget::SetInteractionAction(
	const FDataTableRowHandle& InInputActionRow, const FText& InActionText, UTexture2D* InIcon)
{
	InputActionRow = InInputActionRow;
	ActionText = InActionText;
	Icon = InIcon;

	RefreshAction();
}

void UMetropiaInteractionActionWidget::RefreshAction()
{
	// 행이 비어 있으면 WBP에 미리 지정한 CommonActionWidget의 입력 액션을 그대로 둔다.
	if (IsValid(CommonActionWidget_Key) && !InputActionRow.IsNull())
	{
		CommonActionWidget_Key->SetInputAction(InputActionRow);
	}

	if (IsValid(TextBlock_ActionText))
	{
		TextBlock_ActionText->SetText(ActionText);
	}

	if (IsValid(Image_Icon))
	{
		if (IsValid(Icon))
		{
			Image_Icon->SetBrushFromTexture(Icon);
		}
		Image_Icon->SetVisibility(IsValid(Icon) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
