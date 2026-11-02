/*
* [261029] 연출 크기와 타이밍을 위젯 애니메이션에서 제어
* [261029] 명중 연출의 시작 크기를 세 배로 확대
* [261029] 명중마다 풀 위젯 연출을 처음부터 재생
* [261029] 크로스헤어 명중 위젯 재사용과 UI 사운드 재생 지원
* @date 2026-10-29
*/
/*
* [260714] 탄착 지점 피격 이펙트 위젯 신규 작성
* [260715] 위젯 소유 액터 명시 주입으로 애니 종료 파괴 경로 수정 (Outer 체인 무효 — InitWidget은 GameInstance outer)
* [260720] 재생 애니를 이름으로 지정받게 변경(하드코딩 제거) + 소유 액터 없으면 자기 제거(크로스헤어 경로)
* @date 2026-07-20
*/

/**
 * @class : 히트 이펙트를 표시하는 피격 이펙트 위젯 (월드 탄착 액터 / 크로스헤어 중앙 공용)
 * @author : 강성근
 * @details :
 * 		- 재생할 위젯 애니메이션은 CueNotify가 지정한 이름(SetHitAnimationName)으로 조회해 재생한다.
 * 		  이름이 비었거나 못 찾으면 BindWidgetAnimOptional로 바인딩된 Animation_Hit를 폴백으로 쓴다.
 * 		- 애니메이션 종료 시: 소유 액터가 주입돼 있으면 그 액터를 파괴(월드 경로),
 * 		  없으면 자신을 RemoveFromParent(크로스헤어 경로). 애니가 없으면 월드는 액터 LifeSpan 폴백.
 * 		- 소유 액터는 AMetropiaHitEffectActor가 InitHitEffect에서 명시적으로 주입한다
 * 		  (WidgetComponent의 InitWidget이 위젯을 GameInstance에 outer하므로 Outer 체인으로는 못 찾는다).
 * 		- 일반/치명타 구분은 C++ 분기가 아니라 WBP 애셋 2종(GameplayCueNotify가 선택)으로 처리한다.
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaHitEffectWidget.generated.h"

class UWidgetAnimation;
class AActor;

UCLASS()
class METROPIA_API UMetropiaHitEffectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 소유 히트 이펙트 액터를 명시적으로 주입한다. AMetropiaHitEffectActor::InitHitEffect에서 호출.
	void SetOwningHitEffectActor(AActor* InOwningActor);

	// 재생할 위젯 애니메이션 이름을 주입한다. NativeConstruct(최초 렌더) 이전에 호출해야 한다.
	void SetHitAnimationName(FName InAnimationName);
	void SetPooled(bool bInPooled);
	void PlayPooledHitEffect();
	void StopPooledHitEffect();

protected:
	virtual void NativeConstruct() override;

	// 이름 미지정/조회 실패 시 쓰는 폴백 애니메이션. WBP에서 같은 이름으로 만들면 자동 바인딩된다.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animation_Hit;

private:
	// 주입된 이름의 위젯 애니메이션을 조회한다. 없으면 Animation_Hit 폴백을 반환.
	UWidgetAnimation* ResolveHitAnimation() const;

	// 애니메이션 종료 시 소유 액터를 파괴하거나(월드), 소유 액터가 없으면 자신을 제거한다(크로스헤어).
	UFUNCTION()
	void HandleHitAnimationFinished();

	bool bPooled = false;
	TWeakObjectPtr<AActor> OwningHitEffectActor;

	// CueNotify가 지정한 재생 애니메이션 이름 (None이면 Animation_Hit 폴백)
	FName HitAnimationName = NAME_None;
};
