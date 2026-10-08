/*
* [260714] 탄착 지점 피격 이펙트 위젯 신규 작성
* @date 2026-07-14
*/

/**
 * @class : 탄착 지점 히트 이펙트 액터의 위젯컴포넌트에 표시되는 피격 이펙트 위젯
 * @author : 강성근
 * @details :
 * 		- WBP에서 이 클래스를 부모로 지정하고 Animation_Hit 위젯 애니메이션을 만들면 생성 시 자동 재생된다.
 * 		- 애니메이션 종료 시 소유 액터(히트 이펙트 액터)를 파괴한다. 애니메이션이 없으면
 * 		  액터의 LifeSpan 폴백이 수명을 관리한다.
 * 		- 일반/치명타 구분은 C++ 분기가 아니라 WBP 애셋 2종(GameplayCueNotify가 선택)으로 처리한다.
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaHitEffectWidget.generated.h"

class UWidgetAnimation;

UCLASS()
class METROPIA_API UMetropiaHitEffectWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	// 피격 이펙트 애니메이션. WBP에서 같은 이름으로 만들면 자동 바인딩된다.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animation_Hit;

private:
	// 애니메이션 종료 시 위젯컴포넌트의 소유 액터를 파괴한다.
	UFUNCTION()
	void HandleHitAnimationFinished();
};
