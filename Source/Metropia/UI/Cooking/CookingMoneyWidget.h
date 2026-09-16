#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CookingMoneyWidget.generated.h"

class AMeropiaCookingGameMode;
class UCookingMoneyGainPopupWidget;
class UOverlay;
class UTextBlock;

/**
 * @brief 요리 플레이의 현재 Money를 표시하고 양수 증가마다 팝업을 생성하는 위젯
 * @author 이성호
 */
UCLASS()
class METROPIA_API UCookingMoneyWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> MoneyText;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UOverlay> PopupOverlay;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Money")
	TSubclassOf<UCookingMoneyGainPopupWidget> MoneyGainPopupWidgetClass;

	// 월드 공간 코인 팝업과 중복으로 보이면 끈다. 기본값은 기존 동작 유지.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Money")
	bool bShowHudGainPopup = true;

private:
	UFUNCTION()
	void HandleMoneyChanged(int32 NewMoney, int32 Delta);

	void UpdateMoneyText(int32 NewMoney);

	UPROPERTY()
	TObjectPtr<AMeropiaCookingGameMode> CachedGameMode;
};
