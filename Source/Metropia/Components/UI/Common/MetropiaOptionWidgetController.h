/*
* [260922] UMetropiaSystemWidgetController에 있던 옵션 위젯 작동 로직을 전용 컨트롤러로 분리
* [260922] 마스터 볼륨 조절과 뮤트 체크박스 처리 추가
* [260922] 옵션 위젯이 닫히면 전투 조준 추적을 다시 켜도록 추가
* [260923] 인게임 PC일 때 옵션 위젯이 닫히면 입력 모드를 GameAndUI로 복구
* [260930] 로비 버튼 클릭 시 이동할 레벨(LobbyLevel) 변수 추가
* [261002] 해상도·전체화면은 변경 즉시 적용하지 않고 적용 버튼을 눌러야 반영되도록 변경
* @date 2026-09-22
* @date 2026-09-23
* @date 2026-09-30
* @date 2026-10-02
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
 * @detail [260930] 로비 버튼을 누르면 LobbyLevel로 이동하고, 지정되지 않았으면 화면에 오류를 출력한다.
 * @detail [261002] 해상도·전체화면 변경은 즉시 적용하지 않는다. 현재 설정과 달라지면 적용 버튼을 Visible로 보여주고, 버튼을 눌러야 적용·저장한다.
 * @author : 강성근
 */

class UAnalogSlider;
class UBaseWidget;
class UButton;
class UCheckBox;
class UCommonActivatableWidget;
class UComboBoxString;
class UGameUserSettings;
class UMetropiaOptionButton;
class UMetropiaOptionWidget;
class UTextBlock;
class UWorld;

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
		UButton* InExitButton,
		UMetropiaOptionButton* InApplyResolutionButton);

	// 마스터 볼륨(0.0~1.0)을 사운드 서브시스템에 적용하고 슬라이더·텍스트를 동기화한다.
	UFUNCTION(BlueprintCallable)
	void SetMasterVolume(float InVolume);

protected:
	// 메뉴 스택에 표시할 옵션 위젯 클래스
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UCommonActivatableWidget> OptionWidgetClass;

	// 로비 버튼을 눌렀을 때 이동할 레벨
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Level")
	TSoftObjectPtr<UWorld> LobbyLevel;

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
	static bool IsFullScreenSettings(const UGameUserSettings& Settings);

	// 콤보박스·체크박스 선택이 현재 게임 유저 설정과 다른지 확인한다.
	bool HasPendingDisplayChange() const;

	// 변경 사항이 있으면 적용 버튼을 Visible, 없으면 Hidden으로 맞춘다.
	void RefreshApplyResolutionButton();

	UFUNCTION()
	void HandleOptionResolutionSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandleOptionFullScreenCheckStateChanged(bool bIsChecked);

	UFUNCTION()
	void HandleOptionApplyResolutionButtonClicked();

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
	TWeakObjectPtr<UMetropiaOptionButton> OptionApplyResolutionButton;

	bool bIsInitializingOption = false;

	// 뮤트 해제 시 되돌릴 볼륨
	float PreMuteVolume = 1.0f;
};
