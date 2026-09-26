/*
* [260922] 요리 메인 위젯의 BindWidget 노출 및 수익 표시 진입점 추가
* [260922] IsVariable 체크된 Button_0 BindWidget 노출 추가
* [260922] 남은 시간 표시 진입점 추가
* [260922] 남은 시간 게이지 표시 진입점 추가
* @date 2026-09-22
* [260923] 주문 프레젠터용 ListView 접근 함수 추가
* @date 2026-09-23
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CookingMainWidget.generated.h"

class UButton;
class UCommonListView;
class UIncomeWidget;
class URemainTimeBar;

/** 요리 화면의 주문 목록, 매출, 남은 시간 위젯을 소유하고 표시를 갱신한다. */
UCLASS()
class METROPIA_API UCookingMainWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetIncomeText(const FText& InText);
	void SetRemainTimeText(const FText& InText);
	void SetRemainTimeProgress(float Progress);
	UCommonListView* GetOrdersListView() const;

protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> Button_0;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonListView> CommonListView_Orders;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UIncomeWidget> WBP_IncomeWidget;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<URemainTimeBar> WBP_RemainTimeBar;
};
