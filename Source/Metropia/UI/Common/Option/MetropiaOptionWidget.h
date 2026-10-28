/*
* [261023] 감마 버튼 바인딩과 팝업에 표시할 감마 위젯 클래스 설정 추가
* [261023] 옵션 내부 팝업 스택 바인딩 및 뒤로가기를 변경사항 확인 경로로 통합
* @date 2026-10-23
* [260922] 해상도·전체화면·버튼 작동 로직을 UMetropiaSystemWidgetController로 이동. View는 BindWidget과 SetVisibility만 유지
* [260922] 옵션 작동 로직을 UMetropiaOptionWidgetController로 재이동(전용 컨트롤러로 분리)
* [261002] 해상도·전체화면 적용 버튼(Widget_ApplyResolution) BindWidgetOptional 추가
* [261021] 활성화 시 컨트롤러에 알려 인게임 일시정지, ESC(CommonUI 뒤로가기)로 닫히게 함 (KAN-1020)
* @date 2026-09-22
* @date 2026-10-02
* @date 2026-10-21
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Metropia/UI/Interfaces/WidgetQuitGameInterface.h"
#include "Metropia/UI/Interfaces/WidgetResumeInterface.h"
#include "MetropiaOptionWidget.generated.h"

class UTextBlock;
class UMetropiaOptionButton;
class UButton;
class UBaseWidget;
class UCheckBox;
class UComboBoxString;
class UAnalogSlider;
class UCommonActivatableWidgetStack;
class UMetropiaGammaSettingsWidget;

/**
 * @class : 해상도·전체화면을 설정하는 옵션 위젯
 * @detail : 지원 해상도를 콤보박스로 채우고 전체화면 체크박스와 함께, 선택이 바뀌면 게임 유저 설정에 적용한다.
 * @detail [260922] BindWidget 참조와 SetVisibility류 View 제어만 담당한다. 초기화·이벤트 처리 등 작동 로직은 UMetropiaOptionWidgetController::InitializeOptionWidget으로 이동했다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UMetropiaOptionWidget : public UCommonActivatableWidget,
	public IWidgetResumeInterface, public IWidgetQuitGameInterface
{
	GENERATED_BODY()

public:
	UMetropiaOptionWidget(const FObjectInitializer& ObjectInitializer);

	virtual void NativeConstruct() override;

	virtual void ResumeWidget_Implementation() override;
	virtual void QuitGame_Implementation() override;

	void SetLobbyButtonVisibility(const ESlateVisibility& InVisibility);
	void SetExitButtonVisibility(const ESlateVisibility& InVisibility);
	UCommonActivatableWidgetStack* GetPopupWidgetStack() const { return WidgetStack_Popup; }
	TSubclassOf<UMetropiaGammaSettingsWidget> GetGammaSettingsWidgetClass() const { return GammaSettingsWidgetClass; }

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UMetropiaGammaSettingsWidget> GammaSettingsWidgetClass;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaOptionButton> Widget_Gamma;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> WidgetStack_Popup;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UComboBoxString> ComboBoxString_Resolution;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCheckBox> CheckBox_FullScreen;

	// 해상도·전체화면 변경 사항이 있을 때만 보이는 적용 버튼. 없는 옵션 위젯 BP도 있으므로 Optional.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaOptionButton> Widget_ApplyResolution;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> Widget_Back;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> Widget_Lobby;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> Widget_Exit;
	
	// 볼륨
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_VolumeValueText;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UAnalogSlider> AnalogSlider_Volume;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCheckBox> CheckBox_Mute;

private:
	virtual bool NativeOnHandleBackAction() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
};
