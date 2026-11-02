/*
* [261029] 이전 중단 완료가 새 재생을 종료하지 않도록 풀 연출 일시 정지
* [261029] 위젯 애니메이션으로 연출하고 명중마다 처음부터 재생
* [261029] 명중 연출의 시작 크기를 세 배로 확대
* [261029] 명중마다 연출 시간을 초기화하고 수렴과 페이드를 다시 적용
* [261029] 풀 위젯의 명중 연출 재시작 및 UI 사운드 재생
* @date 2026-10-29
*/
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
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaHitEffectWidget::SetOwningHitEffectActor(AActor* InOwningActor)
{
	OwningHitEffectActor = InOwningActor;
}

void UMetropiaHitEffectWidget::SetHitAnimationName(FName InAnimationName)
{
	HitAnimationName = InAnimationName;
}

void UMetropiaHitEffectWidget::SetPooled(bool bInPooled)
{
	bPooled = bInPooled;
}

void UMetropiaHitEffectWidget::StopPooledHitEffect()
{
	if (UWidgetAnimation* AnimationToStop = ResolveHitAnimation())
	{
		PauseAnimation(AnimationToStop);
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMetropiaHitEffectWidget::PlayPooledHitEffect()
{
	const FName WidgetClassName = GetClass()->GetFName();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UWidgetAnimation* AnimationToPlay = ResolveHitAnimation())
	{
		UnbindAllFromAnimationFinished(AnimationToPlay);
		FWidgetAnimationDynamicEvent FinishedEvent;
		FinishedEvent.BindDynamic(this, &UMetropiaHitEffectWidget::HandleHitAnimationFinished);
		BindToAnimationFinished(AnimationToPlay, FinishedEvent);
		PlayAnimation(AnimationToPlay, 0.0f, 1);
	}
	if (WidgetClassName == TEXT("WBP_HitEffect_Impact_C"))
	{
		UMetropiaSoundFunctionLibrary::PlayUISound(this, TEXT("UI_NormalHit"));
	}
	else if (WidgetClassName == TEXT("WBP_HitEffect_CriticalImpact_C"))
	{
		UMetropiaSoundFunctionLibrary::PlayUISound(this, TEXT("UI_CriticalHit"));
	}
}

void UMetropiaHitEffectWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (bPooled)
	{
		return;
	}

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
				if (IsValid(Animation) && (Animation->GetFName() == HitAnimationName ||
					Animation->GetName() == HitAnimationName.ToString() + TEXT("_INST")))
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
	if (bPooled)
	{
		if (!IsAnimationPlaying(ResolveHitAnimation()))
		{
			SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}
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
