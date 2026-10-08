/*
* [260714] PlayOnce / NativeOnAnimationFinished 구현 - 1회 재생 후 Collapse
* @date 2026-07-14
*/

// Fill out your copyright notice in the Description page of Project Settings.


#include "BattleProgressBarEffect.h"

#include "Animation/WidgetAnimation.h"

void UBattleProgressBarEffect::PlayOnce()
{
	if (!Emit)
	{
		return;
	}

	// 풀에서 Collapsed 상태였으므로 보이도록 전환 후 1회 재생한다. 순수 연출이라 입력은 막는다
	SetVisibility(ESlateVisibility::HitTestInvisible);
	PlayAnimation(Emit, 0.0f, 1);
}

void UBattleProgressBarEffect::OnAnimationFinished_Implementation(const UWidgetAnimation* Animation)
{
	Super::OnAnimationFinished_Implementation(Animation);

	// Emit 재생이 끝나면 풀로 반납되도록 Collapse 한다
	if (Animation == Emit)
	{
		SetVisibility(ESlateVisibility::Collapsed);
	}
}
