/*
* [261021] 영업 종료 버튼 클릭을 알리는 OnCookingExit 델리게이트 추가, ShowGameCompletedWidget 공개
* [261022] 하단 집계 텍스트는 숫자 전용으로 사용하고 라벨은 BP에서 분리
* [261022] 김밥별 이름·수량·판매총액 텍스트 분리
* [261022] 게임 완료 위젯은 종료 버튼이 아니라 완료 연출 종료 후 스포너가 ShowGameCompletedWidget으로 표시
* @date 2026-10-22
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Metropia/Actor/Cooking/MetropiaCookingOrderType.h"
#include "MetropiaCookingResultWidget.generated.h"

class UMetropiaOptionButton;
class UButton;
class UTextBlock;
class UMetropiaDescriptorBaseWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMetropiaOnGameCompleted, int32, TotalMoney);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMetropiaOnCookingExit, bool, bGameCompleted, int32, TotalMoney);

/**
 * @brief 장사 끝나고 나오는 결과창 위젯
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaCookingResultWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void Show();	
	void SetSuccessCount(int32 value);
	void SetFailCount(int32 value);
	void SetTotalEarnMoney(int32 value);
	void SetItemSales(const TArray<FMetropiaCookingItemSales>& InItemSales);

	// 영업 종료 버튼에서 게임 완료가 최초 확정되었을 때 누적 돈을 전달한다.
	UPROPERTY(BlueprintAssignable, Category="Cooking|Progress")
	FMetropiaOnGameCompleted OnGameCompleted;

	// 영업 종료 버튼을 눌러 결과창을 닫을 때 게임 완료 여부와 누적 돈을 전달한다.
	UPROPERTY(BlueprintAssignable, Category="Cooking|Progress")
	FMetropiaOnCookingExit OnCookingExit;

	// 최초 게임 성공 시 메뉴 스택에 설명 위젯을 표시한다. 완료 연출(시퀀스)이 끝난 뒤 스포너가 호출한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Progress")
	void ShowGameCompletedWidget();

protected:
	// 최초 게임 성공 시 메뉴 스택에 표시할 설명 위젯을 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Progress")
	TSubclassOf<UMetropiaDescriptorBaseWidget> GameCompletedWidgetClass;

	virtual void NativeConstruct() override;
	
	UFUNCTION(BlueprintCallable)
	void HandleExitButtonClicked();
	
	// 주문 성공 횟수
	// 라벨은 SuccessCountLabelText에 두고 이 바인딩에는 숫자만 표시한다.
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> SuccessCountText;
	
	// 주문 실패 횟수
	// 라벨은 FailCountLabelText에 두고 이 바인딩에는 숫자만 표시한다.
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> FailCountText;
	
	// 김밥별 행의 이름, 판매 개수, 실제 누적 판매액을 분리해 표시한다.
	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Normal_NameText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Normal_CountText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Normal_IncomeText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Meat_NameText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Meat_CountText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Meat_IncomeText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Vegetable_NameText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Vegetable_CountText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Vegetable_IncomeText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> VegetableMeat_NameText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> VegetableMeat_CountText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> VegetableMeat_IncomeText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Ectoplasm_NameText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Ectoplasm_CountText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> Ectoplasm_IncomeText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> MeatEctoplasm_NameText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> MeatEctoplasm_CountText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> MeatEctoplasm_IncomeText;

	// 이번 영업의 최종 매출을 마지막 줄에 표시한다.
	// 라벨은 TotalEarnMoneyLabelText에 두고 이 바인딩에는 숫자만 표시한다.
	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> TotalEarnMoneyText;
	
	// 장사 종료 후 플레이할 애니메이션
	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> RiseAnimation;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> ExitButton; // todo 임시로 UMetropiaOptionButton을 사용한다. 추후에 통합된 버튼을 사용할 때 해당 클래스를 변경해야한다.

private:
	void RefreshSalesText();
	void RefreshItemSalesText(UTextBlock* NameText, UTextBlock* CountText, UTextBlock* IncomeText,
		FName ItemId, const FText& DefaultName);

	UPROPERTY(Transient)
	TArray<FMetropiaCookingItemSales> ItemSales;

	int32 TotalEarnMoney = 0;

	// 결과창을 표시할 때 해제하고 최초 버튼 클릭에서 잠근다.
	bool bExitHandled = true;
};
