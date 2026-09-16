/*
* [260714] Emit 1회 재생 함수 PlayOnce와 종료 시 Collapse 처리 추가
* @date 2026-07-14
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BattleProgressBarEffect.generated.h"

/**
 *	@brief	체력바 데미지 화이트박스 이펙트 위젯
 *	@author	강성근
 */

UCLASS()
class METROPIA_API UBattleProgressBarEffect : public UUserWidget
{
	GENERATED_BODY()

public:
	// Emit 애니메이션을 한 번만 재생한다. 재생 시 보이도록 전환하고, 끝나면 자동으로 Collapsed 된다
	void PlayOnce();

protected:
	virtual void OnAnimationFinished_Implementation(const UWidgetAnimation* Animation) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Emit;
};
