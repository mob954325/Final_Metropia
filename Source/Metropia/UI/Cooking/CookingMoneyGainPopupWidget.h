#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CookingMoneyGainPopupWidget.generated.h"

class UTextBlock;
class UWidgetAnimation;

/**
 * @brief Money 증가량을 +N으로 표시하고 1초 애니메이션 후 제거되는 위젯
 * @author 이성호
 */
UCLASS()
class METROPIA_API UCookingMoneyGainPopupWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Cooking|Money")
	void ShowGain(int32 Amount);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> DeltaText;

	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> RiseAndFade;

	// HUD 오버레이처럼 매번 새로 생성해 붙이는 경우 true(기존 동작).
	// UWidgetComponent에 얹어 재사용하는 경우 false — 제거하면 두 번째부터 뜨지 않는다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Money")
	bool bRemoveFromParentOnFinish = true;

private:
	UFUNCTION()
	void HandleRiseAndFadeFinished();
};
