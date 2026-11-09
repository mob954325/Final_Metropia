/*
* [261104] 그라데이션 안내 박스와 DT 페이드 계산 공유
* @date 2026-11-04
*/
/*
* [261104] 호출 경고를 화면 중앙 위쪽에 고정하는 표시 모드 추가
* @date 2026-11-04
*/
/*
* [261006] 호출기 위치를 추적하며 페이드와 깜빡임을 재생하는 텍스트 알림
* [261006] InteractionBar 기준 오프셋 멤버를 제거하고 부모 액터 위치 기준으로 변경
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaInteractionNoticeTypes.h"
#include "MetropiaInteractionNoticeWidget.generated.h"

class UTextBlock;

UCLASS()
class METROPIA_API UMetropiaInteractionNoticeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static float CalculateEffectOpacity(const FMetropiaInteractionNoticeEffectRow& Effect, float Elapsed);

	void InitializeNotice(AActor* InTargetActor, const FText& InText,
		const FMetropiaInteractionNoticeEffectRow& InEffect, bool bInFixedToScreen = false);
	AActor* GetNoticeTarget() const { return TargetActor.Get(); }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void FinishNotice();
	void UpdateNotice();
	float CalculateOpacity(float Elapsed) const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeTextBlock;

	UPROPERTY(Transient)
	FMetropiaInteractionNoticeEffectRow Effect;

	UPROPERTY(Transient)
	FText NoticeText;

	TWeakObjectPtr<AActor> TargetActor;
	bool bFixedToScreen = false;
	double StartTime = 0.0;
	FTimerHandle LifetimeTimer;
};
