/*
* [260714] 탄착 지점 피격 이펙트 위젯 신규 작성
* [260715] 위젯 소유 액터 명시 주입으로 애니 종료 파괴 경로 수정 (Outer 체인 무효 — InitWidget은 GameInstance outer)
* [260720] 재생 애니를 이름으로 조회해 재생 + 소유 액터 없으면 RemoveFromParent(크로스헤어 경로)
* @date 2026-07-20
*/

#include "MetropiaHitEffectWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "GameFramework/Actor.h"

void UMetropiaHitEffectWidget::SetOwningHitEffectActor(AActor* InOwningActor)
{
	OwningHitEffectActor = InOwningActor;
}

void UMetropiaHitEffectWidget::SetHitAnimationName(FName InAnimationName)
{
	HitAnimationName = InAnimationName;
}

void UMetropiaHitEffectWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UWidgetAnimation* AnimationToPlay = ResolveHitAnimation();
	if (IsValid(AnimationToPlay))
	{
		UnbindAllFromAnimationFinished(AnimationToPlay);

		FWidgetAnimationDynamicEvent AnimationFinishedEvent;
		AnimationFinishedEvent.BindDynamic(this, &UMetropiaHitEffectWidget::HandleHitAnimationFinished);
		BindToAnimationFinished(AnimationToPlay, AnimationFinishedEvent);
		PlayAnimation(AnimationToPlay);
	}
}

UWidgetAnimation* UMetropiaHitEffectWidget::ResolveHitAnimation() const
{
	// 이름이 지정되면 생성 클래스의 애니 목록에서 같은 이름을 찾는다. (UWidgetAnimation의 FName이 WBP 변수명과 일치)
	if (!HitAnimationName.IsNone())
	{
		if (const UWidgetBlueprintGeneratedClass* GeneratedClass = Cast<UWidgetBlueprintGeneratedClass>(GetClass()))
		{
			for (UWidgetAnimation* Animation : GeneratedClass->Animations)
			{
				if (IsValid(Animation) && Animation->GetFName() == HitAnimationName)
				{
					return Animation;
				}
			}
		}
	}

	// 이름 미지정/조회 실패 시 폴백
	return Animation_Hit;
}

void UMetropiaHitEffectWidget::HandleHitAnimationFinished()
{
	// 월드 경로: 명시 주입된 소유 액터를 파괴한다. (WidgetComponent가 만든 위젯은 GameInstance에 outer되어
	// Outer 체인으로는 위젯컴포넌트/소유 액터를 찾을 수 없다)
	// 크로스헤어 경로: 소유 액터가 없으므로 뷰포트에서 자신을 제거한다.
	AActor* OwnerActor = OwningHitEffectActor.Get();
	if (IsValid(OwnerActor))
	{
		OwnerActor->Destroy();
	}
	else
	{
		RemoveFromParent();
	}
}
