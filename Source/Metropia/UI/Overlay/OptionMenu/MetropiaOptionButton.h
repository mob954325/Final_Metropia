/*
* [261006] 옵션 버튼의 호버·누름 UI 사운드 바인딩 추가
* @date 2026-10-06
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "MetropiaOptionButton.generated.h"

class UTextBlock;
class UButton;
/**
 * @authors 강성근
 * @details 위젯의 컴포넌트를 C++로 노출시키기 위한 클래스입니다.
 */
UCLASS()
class METROPIA_API UMetropiaOptionButton : public UCommonUserWidget
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> Button;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Txt_Text01;

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandleButtonHovered();

	UFUNCTION()
	void HandleButtonPressed();
};
