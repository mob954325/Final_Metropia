/*
* [261103] SetIncomeAmount 인자를 부호 있는 Delta로 변경(소지금 감소 연출 전달)
*/
/*
* [261030] 장사 종료 시 남은 시간 UI를 숨기는 진입점 추가
* @date 2026-10-30
*/

/*
* [261020] 주문 ListView를 손님 번호별 고정 주문 위젯 3개로 교체
* @date 2026-10-20
*/

/*
* [261001] 수익 위젯에 미니게임 시작 상태 전달
* @date 2026-10-01
* [260922] 요리 메인 위젯의 BindWidget 노출 및 수익 표시 진입점 추가
* [260922] IsVariable 체크된 Button_0 BindWidget 노출 추가
* [260922] 남은 시간 표시 진입점 추가
* [260922] 남은 시간 게이지 표시 진입점 추가
* @date 2026-09-22
* [260923] 주문 프레젠터용 ListView 접근 함수 추가
* @date 2026-09-23
* [260928] 주문 목록·남은 시간 바 등장 애니메이션(Animation_Intro) 바인딩 및 재생 추가
* [260928] Overlay_0 BindWidget 추가, 평소엔 숨기고 미니게임 시작 시 PlayIntroAnimation으로 등장
* @date 2026-09-28
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "CookingMainWidget.generated.h"

class UButton;
class UMetropiaOrderEntryWidget;
class UIncomeWidget;
class UOverlay;
class URemainTimeBar;
class UWidgetAnimation;

/** 요리 화면의 주문 목록, 매출, 남은 시간 위젯을 소유하고 표시를 갱신한다. */
UCLASS()
class METROPIA_API UCookingMainWidget : public UBaseWidget
{
	GENERATED_BODY()

public:
	void SetIncomeText(const FText& InText, bool bMiniGameStarted = false);
	void SetIncomeAmount(int32 Amount, bool bMiniGameStarted, int32 Delta = 0);
	void FinishIncomeFeedback();
	void SetRemainTimeText(const FText& InText);
	void SetRemainTimeProgress(float Progress);
	void HideRemainTime();
	UMetropiaOrderEntryWidget* GetOrderWidget(int32 CustomerNumber) const;

	/* @Briefs 숨겨둔 주문 목록(Overlay_0)과 남은 시간 바를 보이고 Animation_Intro를 재생한다. */
	void PlayIntroAnimation();

protected:
	virtual void NativeOnInitialized() override;

	// WBP의 Animation_Intro: 주문 목록은 왼쪽, 남은 시간 바는 오른쪽 화면 밖에서 오버슈트하며 들어온다.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animation_Intro;

	// 주문 목록과 클립 이미지를 묶는 부모. 등장 애니메이션과 숨김 대상이다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UOverlay> Overlay_Orders;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOrderEntryWidget> WBP_OrderEntryWidget_1;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOrderEntryWidget> WBP_OrderEntryWidget_2;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOrderEntryWidget> WBP_OrderEntryWidget_3;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UIncomeWidget> WBP_IncomeWidget;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<URemainTimeBar> WBP_RemainTimeBar;

private:
	// 숨기기 전 WBP에 지정된 Visibility. 등장할 때 그대로 되돌린다.
	ESlateVisibility OrdersDefaultVisibility = ESlateVisibility::Visible;
	ESlateVisibility RemainTimeDefaultVisibility = ESlateVisibility::Visible;
};
