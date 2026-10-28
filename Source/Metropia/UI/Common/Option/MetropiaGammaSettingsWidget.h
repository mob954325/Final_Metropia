/*
* [261027] 밝기 슬라이더 바인딩과 이벤트를 제거하고 감마 전용 설정으로 복원
* @date 2026-10-27
* [261023] 사용자 정정: 이미지 밝기 제어 제거, 애플리케이션 장면 밝기만 적용
* [261023] 밝기 배율을 설정 서브시스템과 김밥 이미지에 함께 반영
* [261023] 밝기 슬라이더 바인딩 및 감마·밝기 동시 초기화 추가
* [261023] 감마 설정 위젯의 버튼·슬라이더 바인딩과 실제 디스플레이 감마 제어 추가
* @date 2026-10-23
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaGammaSettingsWidget.generated.h"

class UButton;
class USlider;

/** @brief 감마 설정 화면의 디자인은 BP에 두고 입력과 감마 적용을 처리한다. */
UCLASS()
class METROPIA_API UMetropiaGammaSettingsWidget : public UCommonActivatableWidget
{

	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeOnActivated() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> Button_Reset;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> Button_Close;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<USlider> Slider_Gamma;

private:
	void SynchronizeGammaSlider();

	UFUNCTION()
	void HandleGammaChanged(float Value);

	UFUNCTION()
	void HandleResetClicked();

	UFUNCTION()
	void HandleCloseClicked();
};
