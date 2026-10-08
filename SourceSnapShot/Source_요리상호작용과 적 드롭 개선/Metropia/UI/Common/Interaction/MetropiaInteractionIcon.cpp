// Fill out your copyright notice in the Description page of Project Settings.


#include "MetropiaInteractionIcon.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"

/**
 * @brief 애니메이션 종료 콜백 바인드와 초기 숨김을 처리한다.
 * @details NativeConstruct가 아니라 NativeOnInitialized를 쓴다. NativeConstruct는 첫 드로우까지 지연될 수 있어
 *			그 전에 외부가 SetVisibility를 호출하면 초기 숨김이 적용되지 않은 상태라 Fade_In이 재생되지 않는다.
 *			UUserWidget::Initialize는 위젯/애니메이션 바인딩을 끝낸 뒤 NativeOnInitialized를 호출하므로
 *			이 시점에 Fade_In이 이미 유효하고, 이 전체가 UWidgetComponent::InitWidget 안에서 동기적으로 끝난다.
 */
void UMetropiaInteractionIcon::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Fade_In)
	{
		FWidgetAnimationDynamicEvent FinishedDelegate;
		FinishedDelegate.BindDynamic(this, &UMetropiaInteractionIcon::HandleFadeAnimationFinished);
		BindToAnimationFinished(Fade_In, FinishedDelegate);
	}

	// 숨김 상태로 시작한다. 우리 오버라이드가 아니라 부모 구현을 직접 호출해서 생성 시 역재생이 걸리지 않게 한다.
	Super::SetVisibility(ESlateVisibility::Collapsed);
}

void UMetropiaInteractionIcon::SetVisibility(ESlateVisibility InVisibility)
{
	if (GetVisibility() == InVisibility && !bIsFadingOut)
	{
		return;
	}

	if (!IsHiddenVisibility(InVisibility))
	{
		// 표시 전환: 먼저 보이게 만들어야 Slate가 위젯을 tick해서 애니메이션이 진행된다.
		bIsFadingOut = false;
		Super::SetVisibility(InVisibility);

		if (Fade_In)
		{
			PlayAnimation(Fade_In);
		}
		return;
	}

	// 숨김 전환: 애니메이션이 없으면 종료 콜백이 오지 않으므로 즉시 숨긴다.
	if (!Fade_In)
	{
		bIsFadingOut = false;
		Super::SetVisibility(InVisibility);
		return;
	}

	// 이미 역재생 중이면 목표 숨김 값만 갱신하고 다시 재생하지 않는다.
	if (bIsFadingOut)
	{
		PendingHideVisibility = InVisibility;
		return;
	}

	bIsFadingOut = true;
	PendingHideVisibility = InVisibility;
	PlayAnimationReverse(Fade_In);
}

void UMetropiaInteractionIcon::HandleFadeAnimationFinished()
{
	if (!bIsFadingOut)
	{
		// Fade_In 정방향이 끝났다. 이제 RenderTransform을 놓고 다투지 않으므로 미뤄둔 Activate를 적용한다.
		TryApplyActivated();
		return;
	}

	bIsFadingOut = false;
	Super::SetVisibility(PendingHideVisibility);

	// 숨김이 끝났으면 Activate를 놓아준다. 다음에 다시 보일 때 Fade_In 정방향이 RenderTransform을
	// 다시 세우고, 그 뒤에 필요하면 Activate가 새로 적용된다.
	if (Activate)
	{
		StopAnimation(Activate);
	}
	bIsActivated = false;
}

void UMetropiaInteractionIcon::SetLooted(bool bInLooted)
{
	if (Image_Circle)
	{
		Image_Circle->SetVisibility(bInLooted ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (Image_Check)
	{
		Image_Check->SetVisibility(bInLooted ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UMetropiaInteractionIcon::SetActivated(bool bInActivated)
{
	bDesiredActivated = bInActivated;
	TryApplyActivated();
}

void UMetropiaInteractionIcon::TryApplyActivated()
{
	if (!Activate || bIsActivated == bDesiredActivated)
	{
		return;
	}

	// 숨김 상태에서는 Slate가 위젯을 tick하지 않아 재생이 진행되지 않는다.
	if (IsHiddenVisibility(GetVisibility()))
	{
		return;
	}

	// Fade_In과 Activate는 WBP에서 같은 RenderTransform을 애니메이트한다. 동시에 재생하면 서로 덮어써서
	// 아이콘이 사라진다. Fade_In이 끝나면 HandleFadeAnimationFinished가 여기를 다시 호출한다.
	if (IsAnimationPlaying(Fade_In))
	{
		return;
	}

	bIsActivated = bDesiredActivated;

	if (bIsActivated)
	{
		PlayAnimation(Activate);
	}
	else
	{
		PlayAnimationReverse(Activate);
	}
}

bool UMetropiaInteractionIcon::IsHiddenVisibility(ESlateVisibility InVisibility)
{
	return InVisibility == ESlateVisibility::Collapsed || InVisibility == ESlateVisibility::Hidden;
}
