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
	void InitializeNotice(AActor* InTargetActor, const FText& InText,
		const FMetropiaInteractionNoticeEffectRow& InEffect);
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
	double StartTime = 0.0;
	FTimerHandle LifetimeTimer;
};
