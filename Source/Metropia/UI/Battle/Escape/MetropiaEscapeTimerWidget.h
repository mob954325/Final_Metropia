/*
* [261014] 디자이너 위젯을 BindWidget으로 연결하고 C++ 생성·배치 제거
* @date 2026-10-14
* [261013] 엘리베이터 호출 대기시간과 도착 상태를 표시하는 탈출 타이머 추가
* @date 2026-10-13
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaEscapeTimerWidget.generated.h"

class AMetropiaExitCallButtonActor;
class UCanvasPanel;
class UImage;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class METROPIA_API UMetropiaEscapeTimerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UMetropiaEscapeTimerWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category="Escape Timer")
	void StartCountdown(AMetropiaExitCallButtonActor* CallActor);

	UFUNCTION(BlueprintCallable, Category="Escape Timer")
	void ShowArrival();

	UFUNCTION(BlueprintCallable, Category="Escape Timer")
	void CancelCountdown();

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCanvasPanel> CanvasPanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Img_Band;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Img_BandDanger;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Img_SubBanner;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Img_SubBannerDanger;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Txt_Timer;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Txt_Sub;

private:
	void UpdateCountdown(double RemainingSeconds, bool bTimed);
	void UpdateDigits(const FString& Value, const FLinearColor& Color);
	void UpdateDangerBlend(float DeltaSeconds);

	TWeakObjectPtr<AMetropiaExitCallButtonActor> SourceCallActor;
	bool bCounting = false;
	bool bArrived = false;
	bool bDanger = false;
	float DangerBlend = 0.f;
	double ArrivalTime = 0.0;
	FString LastTimerValue;
	FLinearColor LastTimerColor = FLinearColor::Transparent;
};
