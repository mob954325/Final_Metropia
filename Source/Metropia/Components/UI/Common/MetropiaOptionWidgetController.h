/*
* [260922] UMetropiaSystemWidgetController에 있던 옵션 위젯 작동 로직을 전용 컨트롤러로 분리
* [260922] 마스터 볼륨 조절과 뮤트 체크박스 처리 추가
* [260922] 옵션 위젯이 닫히면 전투 조준 추적을 다시 켜도록 추가
* [260923] 인게임 PC일 때 옵션 위젯이 닫히면 입력 모드를 GameAndUI로 복구
* @date 2026-09-22
* @date 2026-09-23
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Types/SlateEnums.h"
#include "MetropiaOptionWidgetController.generated.h"

/**
 * @class : 옵션 위젯(UMetropiaOptionWidget) 전용 컨트롤러
 * @detail : 메뉴 스택에 옵션 위젯을 표시하고, 해상도·전체화면 설정과 뒤로가기·로비·종료 버튼 클릭을 처리한다.
 * @detail [260922] 볼륨 슬라이더와 뮤트 체크박스를 받아 UMetropiaSoundSubsystem의 마스터 볼륨을 조절한다.
 * @detail [260923] 옵션 위젯이 닫히면 조준 추적을 되돌리고, 인게임 PC에 한해 입력 모드를 GameAndUI로 복구한다.
 * @author : 강성근
 */

class UAnalogSlider;
class UBaseWidget;
class UButton;
class UCheckBox;
class UCommonActivatableWidget;
class UComboBoxString;
class UMetropiaOptionWidget;
class UTextBlock;

UCLASS()
class METROPIA_API UMetropiaOptionWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaOptionWidgetController();

	// 메뉴 스택에 옵션 위젯을 표시한다. 이미 떠 있으면 재활성화만 한다.
	UFUNCTION(BlueprintCallable)
	UMetropiaOptionWidget* ShowOptionWidget();

	// 옵션 위젯 BindWidget을 넘겨받아 초기화와 이벤트 바인딩을 대신 수행하는 함수
	void InitializeOptionWidget(
		UMetropiaOptionWidget* InOptionWidget,
		UComboBoxString* InResolutionComboBox,
		UCheckBox* InFullScreenCheckBox,
		UAnalogSlider* InVolumeSlider,
		UTextBlock* InVolumeText,
		UCheckBox* InMuteCheckBox,
		UButton* InBackButton,
		UButton* InLobbyButton,
		UButton* InExitButton);

	// 마스터 볼륨(0.0~1.0)을 사운드 서브시스템에 적용하고 슬라이더·텍스트를 동기화한다.
	UFUNCTION(BlueprintCallable)
	void SetMasterVolume(float InVolume);

protected:
	// 메뉴 스택에 표시할 옵션 위젯 클래스
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UCommonActivatableWidget> OptionWidgetClass;

private:
	void BindOptionWidgetEvents();
	void UnbindOptionWidgetEvents();
	void InitResolutionComboBox();
	void InitFullScreenCheckBox();
	void InitVolumeOption();
	void UpdateVolumeText(float InVolume) const;
	bool IsMuted() const;
	bool IsAllowedAspectRatioResolution(const FIntPoint& Resolution) const;
	FString MakeResolutionText(const FIntPoint& Resolution) const;
	bool ParseResolutionText(const FString& Text, FIntPoint& OutResolution) const;

	UFUNCTION()
	void HandleOptionResolutionSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandleOptionFullScreenCheckStateChanged(bool bIsChecked);

	UFUNCTION()
	void HandleOptionVolumeChanged(float Value);

	UFUNCTION()
	void HandleOptionMuteCheckStateChanged(bool bIsChecked);

	UFUNCTION()
	void HandleOptionBackButtonClicked();

	UFUNCTION()
	void HandleOptionLobbyButtonClicked();

	UFUNCTION()
	void HandleOptionExitButtonClicked();

	// UCommonActivatableWidget::OnDeactivated는 네이티브 델리게이트라 UFUNCTION이 아니다.
	void HandleOptionWidgetDeactivated();

	TWeakObjectPtr<UMetropiaOptionWidget> OptionWidget;
	TWeakObjectPtr<UComboBoxString> OptionResolutionComboBox;
	TWeakObjectPtr<UCheckBox> OptionFullScreenCheckBox;
	TWeakObjectPtr<UAnalogSlider> OptionVolumeSlider;
	TWeakObjectPtr<UTextBlock> OptionVolumeText;
	TWeakObjectPtr<UCheckBox> OptionMuteCheckBox;
	TWeakObjectPtr<UButton> OptionBackButton;
	TWeakObjectPtr<UButton> OptionLobbyButton;
	TWeakObjectPtr<UButton> OptionExitButton;

	bool bIsInitializingOption = false;

	// 뮤트 해제 시 되돌릴 볼륨
	float PreMuteVolume = 1.0f;
};
