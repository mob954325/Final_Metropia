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
	
protected:
	// 최초 게임 성공 시 메뉴 스택에 표시할 설명 위젯을 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Progress")
	TSubclassOf<UMetropiaDescriptorBaseWidget> GameCompletedWidgetClass;

	virtual void NativeConstruct() override;
	
	UFUNCTION(BlueprintCallable)
	void HandleExitButtonClicked();
	
	// 주문 성공 횟수
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> SuccessCountText;
	
	// 주문 실패 횟수
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> FailCountText;
	
	// 김밥별 판매 개수와 금액을 각각 독립된 줄로 표시한다.
	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> NormalKimbapSalesText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> MeatKimbapSalesText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> VegetableKimbapSalesText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> VegetableMeatKimbapSalesText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> EctoplasmKimbapSalesText;

	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> MeatEctoplasmKimbapSalesText;

	// 이번 영업의 최종 매출을 마지막 줄에 표시한다.
	UPROPERTY(BlueprintReadOnly, Category="Cooking|Result", meta=(BindWidget))
	TObjectPtr<UTextBlock> TotalEarnMoneyText;
	
	// 장사 종료 후 플레이할 애니메이션
	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> RiseAnimation;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> ExitButton; // todo 임시로 UMetropiaOptionButton을 사용한다. 추후에 통합된 버튼을 사용할 때 해당 클래스를 변경해야한다.

private:
	void ShowGameCompletedWidget();
	void RefreshSalesText();
	void RefreshItemSalesText(UTextBlock* Text, FName ItemId, const FText& DefaultName);

	UPROPERTY(Transient)
	TArray<FMetropiaCookingItemSales> ItemSales;

	int32 TotalEarnMoney = 0;

	// 결과창을 표시할 때 해제하고 최초 버튼 클릭에서 잠근다.
	bool bExitHandled = true;
};
