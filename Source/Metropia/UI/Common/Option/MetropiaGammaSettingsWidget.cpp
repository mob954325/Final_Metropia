/*
* [261027] 밝기 입력과 초기화 연결 제거, 감마 2.2 복원만 유지
* @date 2026-10-27
* [이전 구현 주석] 기존 노출 보정 방식은 장면에만 적용되어 설정창의 김밥 이미지에 변화가 없었다.
* [이전 구현 주석] 현재는 사용자 정정에 따라 애플리케이션 장면 밝기만 갱신한다.
* [261023] 사용자 정정: 이미지 머티리얼 파라미터 갱신 제거, 장면 밝기만 적용
* [이전 구현 주석] 이미지는 BindWidget에 추가하지 않고 기존 Designer 이름으로 찾는다.
* [261023] 노출 보정 대신 최종 장면 Gain과 김밥 이미지 색상으로 밝기 조절
* [261023] 밝기 배율을 노출 보정으로 적용하고 초기화 버튼으로 두 설정을 복원
* [261023] 슬라이더 값을 실제 감마로 적용하고 기본값 복원·닫기 동작을 C++로 이전
* @date 2026-10-23
*/

#include "MetropiaGammaSettingsWidget.h"

#include "Components/Button.h"
#include "Components/Slider.h"
#include "Engine/Engine.h"

void UMetropiaGammaSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Button_Reset)
	{
		Button_Reset->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleResetClicked);
	}
	if (Button_Close)
	{
		Button_Close->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
	}
	if (Slider_Gamma)
	{
		Slider_Gamma->SetMinValue(1.0f);
		Slider_Gamma->SetMaxValue(3.0f);
		Slider_Gamma->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleGammaChanged);
	}

	SynchronizeGammaSlider();
}

void UMetropiaGammaSettingsWidget::NativeOnActivated()
{
	Super::NativeOnActivated();
	SynchronizeGammaSlider();
}

void UMetropiaGammaSettingsWidget::SynchronizeGammaSlider()
{
	if (GEngine && Slider_Gamma)
	{
		Slider_Gamma->SetValue(GEngine->GetDisplayGamma());
	}
}

void UMetropiaGammaSettingsWidget::HandleGammaChanged(float Value)
{
	if (!GEngine || !Slider_Gamma || !FMath::IsFinite(Value))
	{
		return;
	}

	// 0~1 정규화 없이 슬라이더의 1.0~3.0 값을 실제 감마로 사용한다.
	GEngine->DisplayGamma = FMath::Clamp(Value, Slider_Gamma->GetMinValue(), Slider_Gamma->GetMaxValue());
}

void UMetropiaGammaSettingsWidget::HandleResetClicked()
{
	constexpr float DefaultGamma = 2.2f;
	HandleGammaChanged(DefaultGamma);
	SynchronizeGammaSlider();
}

void UMetropiaGammaSettingsWidget::HandleCloseClicked()
{
	DeactivateWidget();
}
