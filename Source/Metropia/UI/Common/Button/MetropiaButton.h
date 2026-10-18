/*
* [261006] 공통 버튼의 호버·누름 UI 사운드 바인딩 추가
* @date 2026-10-06
* [260930] WBP_Button의 C++ 부모 클래스 추가, 내부 Button을 C++로 노출
* @date 2026-09-30
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "MetropiaButton.generated.h"

class UButton;

/**
 * @details WBP_Button의 컴포넌트를 C++로 노출시키기 위한 클래스입니다.
 */
UCLASS()
class METROPIA_API UMetropiaButton : public UCommonUserWidget
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> Button;

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandleButtonHovered();

	UFUNCTION()
	void HandleButtonPressed();
};
