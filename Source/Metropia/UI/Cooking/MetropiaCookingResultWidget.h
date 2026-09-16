#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaCookingResultWidget.generated.h"

class UButton;
class UTextBlock;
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
	
protected:
	virtual void NativeConstruct() override;
	
	UFUNCTION()
	void HandleExitButtonClicked();
	
	// 주문 성공 횟수
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> SuccessCountText;
	
	// 주문 실패 횟수
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> FailCountText;
	
	// 번 금액
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TotalEarnMoneyText;
	
	// 장사 종료 후 플레이할 애니메이션
	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> RiseAnimation;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> ExitButton;
};
