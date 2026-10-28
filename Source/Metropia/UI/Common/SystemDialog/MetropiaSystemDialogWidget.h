/*
* [261023] 재사용 가능한 확인 및 취소 콜백과 응답 후 닫기 처리 추가
* [261023] ESC 취소 및 Enter 확인 입력을 기존 버튼 클릭 이벤트에 연결
* [261023] 시스템 대화상자의 위젯 바인딩과 버튼 영역 표시 및 메시지 설정 기능 추가
* @date 2026-10-23
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaSystemDialogWidget.generated.h"

class UMetropiaOptionButton;
class USizeBox;
class UTextBlock;

/**
 * @details WBP_SystemDialog의 위젯 참조와 표시 상태를 제어하는 공통 대화상자 뷰.
 */
UCLASS()
class METROPIA_API UMetropiaSystemDialogWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category="Metropia|SystemDialog", meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> WBP_Button_Confirm;

	UPROPERTY(BlueprintReadOnly, Category="Metropia|SystemDialog", meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> WBP_Button_Cancel;

	UPROPERTY(BlueprintReadOnly, Category="Metropia|SystemDialog", meta=(BindWidget))
	TObjectPtr<USizeBox> SizeBox_Confirm;

	UPROPERTY(BlueprintReadOnly, Category="Metropia|SystemDialog", meta=(BindWidget))
	TObjectPtr<USizeBox> SizeBox_Cancel;

	UPROPERTY(BlueprintReadOnly, Category="Metropia|SystemDialog", meta=(BindWidget))
	TObjectPtr<UTextBlock> MessageText;

	// 버튼을 감싸는 영역에 적용한다. Collapsed는 해당 영역의 배치 공간도 제거한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|SystemDialog")
	void SetConfirmVisibility(ESlateVisibility InVisibility);

	UFUNCTION(BlueprintCallable, Category="Metropia|SystemDialog")
	void SetCancelVisibility(ESlateVisibility InVisibility);

	UFUNCTION(BlueprintCallable, Category="Metropia|SystemDialog")
	void SetMessageText(const FText& InText);

	void ConfigureDialog(const FText& InText, FSimpleDelegate InConfirmed, FSimpleDelegate InCancelled);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual bool NativeOnHandleBackAction() override;

private:
	UFUNCTION()
	void HandleConfirmed();

	UFUNCTION()
	void HandleCancelled();

	void ResolveDialog(bool bConfirmed);
	FSimpleDelegate ConfirmedCallback;
	FSimpleDelegate CancelledCallback;
	bool bResponseHandled = false;

	void ClickDialogButton(UMetropiaOptionButton* InButton, USizeBox* InButtonArea);
};
