/*
* [261104] 기존 그라데이션을 보존하며 DT 기반 안내 문구와 효과 재생
* @date 2026-11-04
*/
/*
* [261026] 시간 없이 안내 문구만 띄우는 StartMessage, 도착 문구를 받는 ShowArrivalMessage 추가(KAN-1057)
* @date 2026-10-26
* [261014] 디자이너 위젯을 BindWidget으로 연결하고 C++ 생성·배치 제거
* @date 2026-10-14
* [261013] 엘리베이터 호출 대기시간과 도착 상태를 표시하는 탈출 타이머 추가
* @date 2026-10-13
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionNoticeTypes.h"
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
	void StartNotice(AActor* TargetActor, const FText& Message,
		const FMetropiaInteractionNoticeEffectRow& Effect);
	AActor* GetNoticeTarget() const { return NoticeTarget.Get(); }

	UMetropiaEscapeTimerWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category="Escape Timer")
	void StartCountdown(AMetropiaExitCallButtonActor* CallActor);

	// 타이머 줄을 숨기고 아래 안내 박스에 문구만 띄운다. (지하철 호출 대기 등)
	UFUNCTION(BlueprintCallable, Category="Escape Timer")
	void StartMessage(const FText& Message);

	UFUNCTION(BlueprintCallable, Category="Escape Timer")
	void ShowArrival();

	// 도착 문구를 지정해 초록색으로 띄우고 잠시 뒤 사라진다.
	UFUNCTION(BlueprintCallable, Category="Escape Timer")
	void ShowArrivalMessage(const FText& Message);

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
	UPROPERTY(Transient)
	FMetropiaInteractionNoticeEffectRow NoticeEffect;
	TWeakObjectPtr<AActor> NoticeTarget;
	bool bNoticeActive = false;
	double NoticeStartTime = 0.0;

	void UpdateCountdown(double RemainingSeconds, bool bTimed);
	void UpdateDigits(const FString& Value, const FLinearColor& Color);
	void UpdateDangerBlend(float DeltaSeconds);
	void SetTimerRowVisible(bool bVisible);

	TWeakObjectPtr<AMetropiaExitCallButtonActor> SourceCallActor;
	bool bCounting = false;
	bool bArrived = false;
	bool bDanger = false;
	float DangerBlend = 0.f;
	double ArrivalTime = 0.0;
	FString LastTimerValue;
	FLinearColor LastTimerColor = FLinearColor::Transparent;
};
