 /**
 * @class : 쿠킹미니게임의 베이스위젯입니다.
 * @authors : 강성근
 */
#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "BusinessCookWidget.generated.h"

 class UCommonActionWidget;
 class UTextBlock;
 class UImage;
 class UCommonBoundActionButton;
 class UCanvasPanelSlot;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCookCompletedSignature, bool, isSucceed);

UCLASS()
class METROPIA_API UBusinessCookWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
protected:
	UFUNCTION(BlueprintNativeEvent)
	void OnGameStarted();
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> BackGroundImage;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> FoodNameText;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> FoodAmountText;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCommonBoundActionButton> EscapeBoundActionButton;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCommonBoundActionButton> ConfirmBoundActionButton;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCommonActionWidget> ConfirmActionView;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> ConfirmLine;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> ProgressImage;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> SuccessPointImage;
	
public:
	void NativeConstruct() override;
	void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
	UFUNCTION(BlueprintCallable)
	void StartGame();
	
	UFUNCTION(BlueprintCallable)
	void SetFoodName(const FName FoodRowName);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cook|Data")
	float LineSpeed = 5.0f;

	UPROPERTY(VisibleAnywhere, BlueprintAssignable, Category="Cook|Delegate")
	FOnCookCompletedSignature OnCookCompletedSignature;
	
private:
	UFUNCTION()
	void OnPressedConfirm();
	
	UFUNCTION()
	void OnPressedCancel();
	
	void UpdateConfirmLine(float InDeltaTime);
	void OnSuccess();
	void OnFail();
	
	UCanvasPanelSlot* GetCanvasPanelSlot(UImage* Image) const;
	float GetCanvasSlotLeftX(const UCanvasPanelSlot* CanvasSlot) const;
	float GetCanvasSlotRightX(const UCanvasPanelSlot* CanvasSlot) const;
	float GetNormalizedProgressX(float CanvasX) const;
	void CacheSuccessPointRange();
	bool IsConfirmLineInSuccessPoint() const;
	void StopWithFail();
	
	void InitConfirmBar() const;
	
	bool bIsStarted = false;
	bool bHasSuccessPointRange = false;
	
	float ProgressImageLeftX = 0.0f;
	float ProgressImageRightX = 0.0f;
	float SuccessPointStartRate = 0.0f;
	float SuccessPointEndRate = 0.0f;
	
	FDelegateHandle ConfirmHandle;
	FDelegateHandle EscapeHandle;
};
