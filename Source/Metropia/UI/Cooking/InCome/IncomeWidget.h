/*
* [261103] 소지금 감소 연출용 LossColor/LossSoundId 추가, SetMoneyAmount 인자를 부호 있는 Delta로 변경
*/
/*
* [261001] 미니게임 시작 전후 라벨 문구를 위젯 편집 속성으로 노출
* @date 2026-10-01
* [260922] WBP_IncomeWidget C++ 부모 클래스 신규 작성: Is Variable 컴포넌트 BindWidget 노출
* [260922] SetMoneyText 추가: Controller가 값을 넣어주면 표시만 하는 View 전용 함수
*/

/**
 * @class 요리 매출(수익)을 표시하는 위젯입니다.
 * @date 2026-09-22
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "IncomeWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UHorizontalBox;
class UImage;
class UOverlay;
class UTextBlock;
class UVerticalBox;
class UWidgetAnimation;

UCLASS()
class METROPIA_API UIncomeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 매출 텍스트를 표시한다. 값 조회·가공은 Controller가 담당하고, 이 위젯은 표시만 한다.
	void SetMoneyText(const FText& InText, bool bInMiniGameStarted = false);
	// Amount is the existing controller's authoritative display target; Delta is the signed change of the event.
	// A positive Delta plays the gain feedback only during a round, a negative Delta plays the deduction feedback anytime.
	void SetMoneyAmount(int32 Amount, bool bInMiniGameStarted, int32 Delta = 0);
	void FinishFeedback();

protected:
	virtual void NativeConstruct() override;
	virtual void NativePreConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Income|Feedback")
	FLinearColor GainColor = FLinearColor(1.f, 0.76f, 0.16f, 1.f);

	// Color of the deduction feedback (popup, sparkle and the value text while it counts down).
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Income|Feedback")
	FLinearColor LossColor = FLinearColor(1.f, 0.2f, 0.2f, 1.f);

	// Uses the existing sound subsystem and its volume settings. None disables the completion sound.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Income|Feedback")
	FName CompletionSoundId = TEXT("SFX_Cook_CoinGain");

	// Sound played when a deduction finishes counting. None (default) keeps the deduction silent.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Income|Feedback")
	FName LossSoundId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Income", meta=(DisplayName="미니게임 시작 전 라벨"))
	FText BeforeMiniGameLabel = NSLOCTEXT("IncomeWidget", "BeforeMiniGameLabel", "총 소지금");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Income", meta=(DisplayName="미니게임 시작 후 라벨"))
	FText AfterMiniGameLabel = NSLOCTEXT("IncomeWidget", "AfterMiniGameLabel", "현재 매출");

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Label;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Value;

private:
	friend class FIncomeFeedbackTest;
	void EnsureFeedbackWidgets();
	void UpdateFeedbackPosition();
	void RestoreValueAppearance();
	void DisplayAmount();

	// Transient UMG tracks are built once per widget, with no changes to the Blueprint layout.
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> FeedbackCanvas;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Text_Gain;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Text_Sparkle;
	UPROPERTY(Transient)
	TObjectPtr<UWidgetAnimation> Animation_Gain;
	UPROPERTY(Transient)
	TObjectPtr<UWidgetAnimation> Animation_Sparkle;
	UPROPERTY(Transient)
	TObjectPtr<UWidgetAnimation> Animation_ValuePulse;

	// Color and kind of the feedback in flight, so the tick keeps using the one that started it.
	FLinearColor ActiveFeedbackColor = FLinearColor::White;
	bool bDeductionFeedback = false;

	FSlateColor DefaultValueColor;
	FWidgetTransform DefaultValueTransform;
	FVector2D DefaultValuePivot;
	double DisplayedMoney = 0.0;
	double CountStartMoney = 0.0;
	int32 TargetMoney = 0;
	float FeedbackElapsed = 0.f;
	bool bHasMoney = false;
	bool bFeedbackPlaying = false;
	bool bCountCompleted = false;
	bool bAppearanceCaptured = false;
	void UpdateLabel();
	bool bMiniGameStarted = false;
};
