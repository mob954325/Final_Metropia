/*
* [260714] 탄착 지점 피격 이펙트 위젯 신규 작성
* @date 2026-07-14
*/

#include "MetropiaHitEffectWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/WidgetComponent.h"

void UMetropiaHitEffectWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (IsValid(Animation_Hit))
	{
		FWidgetAnimationDynamicEvent AnimationFinishedEvent;
		AnimationFinishedEvent.BindDynamic(this, &UMetropiaHitEffectWidget::HandleHitAnimationFinished);
		BindToAnimationFinished(Animation_Hit, AnimationFinishedEvent);
		PlayAnimation(Animation_Hit);
	}
}

void UMetropiaHitEffectWidget::HandleHitAnimationFinished()
{
	// 위젯컴포넌트(Outer 체인)를 거슬러 소유 액터를 찾는다. (BattleDamageWidget과 동일 방식)
	if (const UWidgetComponent* OwningComponent = GetTypedOuter<UWidgetComponent>())
	{
		if (AActor* OwnerActor = OwningComponent->GetOwner())
		{
			OwnerActor->Destroy();
		}
	}
}
