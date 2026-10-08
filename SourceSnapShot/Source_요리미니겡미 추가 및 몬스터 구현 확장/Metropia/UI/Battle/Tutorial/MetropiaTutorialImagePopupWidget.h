#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaTutorialImagePopupWidget.generated.h"

class UButton;
class UImage;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialWidgetClicked);

/**
 * @brief MetropiaTutorialImageDataAsset를 띄우는 위젯 
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaTutorialImagePopupWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Tutorial")
	FOnTutorialWidgetClicked OnTutorialWidgetClicked;

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void SetTutorialTexture(UTexture2D* Texture);
	
protected:
	virtual void NativeConstruct() override;

	virtual FReply NativeOnMouseButtonDown(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent
	) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Tutorial;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Close;

private:
	UFUNCTION()
	void HandleCloseButtonClicked();
};
