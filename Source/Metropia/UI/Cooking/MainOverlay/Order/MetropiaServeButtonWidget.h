/*
* [261016] 서빙 버튼의 입력·활성 색상·호버 및 누름 사운드를 독립 위젯으로 분리
* @date 2026-10-16
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaServeButtonWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnServeButtonClicked);

UCLASS()
class METROPIA_API UMetropiaServeButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Cooking|ServeButton")
	void SetServeButtonEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category="Cooking|ServeButton")
	void SetHovered(bool bHovered);

	/* @Briefs 부모가 입력을 받는 주문 위젯에서도 엔트리의 누름 사운드를 재생한다. */
	// [261016] 서빙 버튼을 부모가 대신 누르는 경우에도 같은 사운드를 사용한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|ServeButton")
	void PlayPressedSound();

	UPROPERTY(BlueprintAssignable, Category="Cooking|ServeButton")
	FOnServeButtonClicked OnServeClicked;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> Button_Serve;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_OrderButton;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_Serve;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|ServeButton")
	FLinearColor ServeButtonDisabledColor = FLinearColor(0.35f, 0.35f, 0.35f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|ServeButton")
	FLinearColor ServeButtonActiveColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|ServeButton")
	FLinearColor ServeButtonHoveredColor = FLinearColor(1.0f, 0.85f, 0.45f, 1.0f);

private:
	void UpdateButtonColor();

	UFUNCTION()
	void HandleHovered();

	UFUNCTION()
	void HandleUnhovered();

	UFUNCTION()
	void HandleClicked();

	bool bServeButtonEnabled = true;
	bool bServeButtonHovered = false;
};
