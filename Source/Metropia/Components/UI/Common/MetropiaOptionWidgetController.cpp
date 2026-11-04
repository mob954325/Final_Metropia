/*
* [261102] 시야거리·식생 제거, AA 방식 선택 및 아이콘 탭 지원
* @date 2026-11-02
*/
/*
* [261102] 일반 옵션 디자인을 보존하고 별도 고급 그래픽 WBP와 연결
* @date 2026-11-02
*/
/*
* [261030] 고급 그래픽 옵션 및 일반/고급 탭 연결
* @date 2026-10-30
*/
/*
* [261023] 감마 버튼 이벤트 연결·해제 및 감마 설정 팝업 추가 처리
* [261023] 옵션 종료 시 시스템 확인창 표시, 취소 시 옵션창과 미적용 선택 유지
* [261023] Dirty 상태에서 Back을 누르면 적용 또는 버리기 확인창을 옵션 팝업 스택에 표시
* @date 2026-10-23
* [260922] UMetropiaSystemWidgetController에 있던 옵션 위젯 작동 로직을 전용 컨트롤러로 분리
* [260922] 마스터 볼륨 조절과 뮤트 체크박스 처리 추가
* [260922] 옵션 위젯이 닫히면 전투 조준 추적을 다시 켜도록 추가
* [260923] 인게임 PC일 때 옵션 위젯이 닫히면 입력 모드를 GameAndUI로 복구
* [260930] 로비 버튼 클릭 시 LobbyLevel로 이동, 미지정이면 PrintStringWithClass로 오류 출력
* [261002] 해상도·전체화면 변경 즉시 적용 제거, 변경 시 적용 버튼(Visible)을 눌러야 적용·저장
* [261008] 전체화면 체크 시 적용 모드를 Fullscreen에서 WindowedFullscreen으로 변경
* [261021] 인게임에서 옵션 위젯이 열려 있는 동안 게임 일시정지, 닫히면 재개 (KAN-1020)
* @date 2026-09-22
* @date 2026-09-23
* @date 2026-09-30
* @date 2026-10-02
* @date 2026-10-08
* @date 2026-10-21
*/

#include "MetropiaOptionWidgetController.h"

#include "AnalogSlider.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Components/ProgressBar.h"
#include "Engine/GameInstance.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGraphicsQualitySubsystem.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Player/Intro/MetropiaIntroPlayerController.h"
#include "Metropia/UI/Common/Option/MetropiaOptionWidget.h"
#include "Metropia/UI/Common/Option/MetropiaGammaSettingsWidget.h"
#include "Metropia/UI/Common/SystemDialog/MetropiaSystemDialogWidget.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "Metropia/UI/Overlay/OptionMenu/MetropiaOptionButton.h"
#include "Widgets/CommonActivatableWidgetContainer.h"


// 디자이너 이름과 엔진 품질 항목을 한 곳에서 연결한다.
struct FMetropiaGraphicsQualityBinding
{
	const TCHAR* WidgetName;
	int32 (UGameUserSettings::*Get)() const;
	void (UGameUserSettings::*Set)(int32);
};
static const FMetropiaGraphicsQualityBinding MetropiaGraphicsBindings[] = {
	{ TEXT("ComboBox_GraphicsShadow"), &UGameUserSettings::GetShadowQuality, &UGameUserSettings::SetShadowQuality },
	{ TEXT("ComboBox_GraphicsGlobalIllumination"), &UGameUserSettings::GetGlobalIlluminationQuality, &UGameUserSettings::SetGlobalIlluminationQuality },
	{ TEXT("ComboBox_GraphicsReflection"), &UGameUserSettings::GetReflectionQuality, &UGameUserSettings::SetReflectionQuality },
	{ TEXT("ComboBox_GraphicsTexture"), &UGameUserSettings::GetTextureQuality, &UGameUserSettings::SetTextureQuality },
	{ TEXT("ComboBox_GraphicsVisualEffect"), &UGameUserSettings::GetVisualEffectQuality, &UGameUserSettings::SetVisualEffectQuality },
	{ TEXT("ComboBox_GraphicsPostProcessing"), &UGameUserSettings::GetPostProcessingQuality, &UGameUserSettings::SetPostProcessingQuality },
	{ TEXT("ComboBox_GraphicsShading"), &UGameUserSettings::GetShadingQuality, &UGameUserSettings::SetShadingQuality },
};

struct FMetropiaAntiAliasingOption
{
	int32 Method;
	const TCHAR* Label;
};
static const FMetropiaAntiAliasingOption MetropiaAntiAliasingOptions[] = {
	{ 0, TEXT("사용 안 함") }, { 1, TEXT("FXAA") }, { 2, TEXT("TAA") }, { 3, TEXT("MSAA") }, { 4, TEXT("TSR") }
};

UMetropiaOptionWidgetController::UMetropiaOptionWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UMetropiaOptionWidget* UMetropiaOptionWidgetController::ShowOptionWidget()
{
	UBaseWidget* BaseWidget = UMetropiaWidgetFunctionLibrary::GetBaseWidget(this);
	if (!IsValid(BaseWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("ShowOptionWidget failed: BaseWidget is invalid."));
		return nullptr;
	}

	UCommonActivatableWidgetStack* MenuWidgetStack = BaseWidget->GetMenuWidgetStack();
	if (!IsValid(MenuWidgetStack))
	{
		UE_LOG(LogTemp, Warning, TEXT("ShowOptionWidget failed: MenuWidgetStack is invalid."));
		return nullptr;
	}

	if (!OptionWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("ShowOptionWidget failed: OptionWidgetClass is not set."));
		return nullptr;
	}

	if (UMetropiaOptionWidget* ActiveOptionWidget = Cast<UMetropiaOptionWidget>(MenuWidgetStack->GetActiveWidget()))
	{
		ActiveOptionWidget->ActivateWidget();
		return ActiveOptionWidget;
	}

	return MenuWidgetStack->AddWidget<UMetropiaOptionWidget>(OptionWidgetClass);
}

void UMetropiaOptionWidgetController::InitializeOptionWidget(
	UMetropiaOptionWidget* InOptionWidget,
	UComboBoxString* InResolutionComboBox,
	UCheckBox* InFullScreenCheckBox,
	UAnalogSlider* InVolumeSlider,
	UTextBlock* InVolumeText,
	UCheckBox* InMuteCheckBox,
	UButton* InBackButton,
	UButton* InLobbyButton,
	UButton* InExitButton,
	UMetropiaOptionButton* InApplyResolutionButton,
	UButton* InGammaButton)
{
	UnbindOptionWidgetEvents();

	OptionWidget = InOptionWidget;
	OptionResolutionComboBox = InResolutionComboBox;
	OptionFullScreenCheckBox = InFullScreenCheckBox;
	OptionVolumeSlider = InVolumeSlider;
	OptionVolumeText = InVolumeText;
	OptionMuteCheckBox = InMuteCheckBox;
	OptionBackButton = InBackButton;
	OptionLobbyButton = InLobbyButton;
	OptionExitButton = InExitButton;
	OptionApplyResolutionButton = InApplyResolutionButton;
	OptionGammaButton = InGammaButton;

	bIsInitializingOption = true;
	InitResolutionComboBox();
	InitFullScreenCheckBox();
	InitGraphicsOptions();
	InitVolumeOption();
	bIsInitializingOption = false;

	// 초기 상태는 현재 설정과 동일하므로 적용 버튼이 Hidden으로 맞춰진다.
	RefreshApplyResolutionButton();

	BindOptionWidgetEvents();
}

void UMetropiaOptionWidgetController::SetMasterVolume(const float InVolume)
{
	const float NewVolume = FMath::Clamp(InVolume, 0.0f, 1.0f);

	UMetropiaSoundFunctionLibrary::SetMasterVolume(this, NewVolume);

	// 슬라이더를 코드로 되돌릴 때 OnValueChanged가 다시 들어오는 것을 막는다.
	const bool bPreviousGuard = bIsInitializingOption;
	bIsInitializingOption = true;
	if (UAnalogSlider* VolumeSlider = OptionVolumeSlider.Get())
	{
		VolumeSlider->SetValue(NewVolume);
	}
	bIsInitializingOption = bPreviousGuard;

	UpdateVolumeText(NewVolume);
}

void UMetropiaOptionWidgetController::BindOptionWidgetEvents()
{
	if (UButton* GammaButton = OptionGammaButton.Get())
	{
		GammaButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleOptionGammaButtonClicked);
	}

	if (UMetropiaOptionWidget* Widget = OptionWidget.Get())
	{
		Widget->OnDeactivated().RemoveAll(this);
		Widget->OnDeactivated().AddUObject(this, &ThisClass::HandleOptionWidgetDeactivated);
	}

	if (UComboBoxString* ComboBox = OptionResolutionComboBox.Get())
	{
		ComboBox->OnSelectionChanged.RemoveDynamic(this, &ThisClass::HandleOptionResolutionSelectionChanged);
		ComboBox->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleOptionResolutionSelectionChanged);
	}

	if (UCheckBox* CheckBox = OptionFullScreenCheckBox.Get())
	{
		CheckBox->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandleOptionFullScreenCheckStateChanged);
		CheckBox->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandleOptionFullScreenCheckStateChanged);
	}

	if (UAnalogSlider* VolumeSlider = OptionVolumeSlider.Get())
	{
		VolumeSlider->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleOptionVolumeChanged);
		VolumeSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleOptionVolumeChanged);
	}

	if (UCheckBox* MuteCheckBox = OptionMuteCheckBox.Get())
	{
		MuteCheckBox->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandleOptionMuteCheckStateChanged);
		MuteCheckBox->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandleOptionMuteCheckStateChanged);
	}

	if (const UMetropiaOptionButton* ApplyResolutionButton = OptionApplyResolutionButton.Get())
	{
		ApplyResolutionButton->Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleOptionApplyResolutionButtonClicked);
	}

	if (UButton* BackButton = OptionBackButton.Get())
	{
		BackButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleOptionBackButtonClicked);
	}

	if (UButton* LobbyButton = OptionLobbyButton.Get())
	{
		LobbyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleOptionLobbyButtonClicked);
	}

	if (UButton* ExitButton = OptionExitButton.Get())
	{
		ExitButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleOptionExitButtonClicked);
	}
}

void UMetropiaOptionWidgetController::UnbindOptionWidgetEvents()
{
	UnbindGraphicsEvents();
	if (UButton* GammaButton = OptionGammaButton.Get())
	{
		GammaButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleOptionGammaButtonClicked);
	}

	if (UMetropiaOptionWidget* Widget = OptionWidget.Get())
	{
		Widget->OnDeactivated().RemoveAll(this);
	}

	if (UComboBoxString* ComboBox = OptionResolutionComboBox.Get())
	{
		ComboBox->OnSelectionChanged.RemoveDynamic(this, &ThisClass::HandleOptionResolutionSelectionChanged);
	}

	if (UCheckBox* CheckBox = OptionFullScreenCheckBox.Get())
	{
		CheckBox->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandleOptionFullScreenCheckStateChanged);
	}

	if (UAnalogSlider* VolumeSlider = OptionVolumeSlider.Get())
	{
		VolumeSlider->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleOptionVolumeChanged);
	}

	if (UCheckBox* MuteCheckBox = OptionMuteCheckBox.Get())
	{
		MuteCheckBox->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandleOptionMuteCheckStateChanged);
	}

	if (const UMetropiaOptionButton* ApplyResolutionButton = OptionApplyResolutionButton.Get())
	{
		ApplyResolutionButton->Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleOptionApplyResolutionButtonClicked);
	}

	if (UButton* BackButton = OptionBackButton.Get())
	{
		BackButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleOptionBackButtonClicked);
	}

	if (UButton* LobbyButton = OptionLobbyButton.Get())
	{
		LobbyButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleOptionLobbyButtonClicked);
	}

	if (UButton* ExitButton = OptionExitButton.Get())
	{
		ExitButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleOptionExitButtonClicked);
	}
}

void UMetropiaOptionWidgetController::InitResolutionComboBox()
{
	UComboBoxString* ComboBox = OptionResolutionComboBox.Get();
	if (!ComboBox)
	{
		return;
	}

	ComboBox->ClearOptions();

	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings)
	{
		return;
	}

	const FIntPoint CurrentResolution = Settings->GetScreenResolution();

	FScreenResolutionArray AvailableResolutions;
	const bool bSuccess = RHIGetAvailableResolutions(
		AvailableResolutions,
		true // RefreshRate 무시
	);

	if (!bSuccess || AvailableResolutions.Num() <= 0)
	{
		// 실패 시 최소한 현재 해상도만 표시
		const FString CurrentResolutionText = MakeResolutionText(CurrentResolution);
		ComboBox->AddOption(CurrentResolutionText);
		ComboBox->SetSelectedOption(CurrentResolutionText);
		return;
	}

	// 현재 모니터에서 가능한 최대 해상도를 구한다.
	// RHIGetAvailableResolutions 결과 중 가장 큰 값을 현재 모니터의 최대 해상도로 본다.
	FIntPoint MaxMonitorResolution(0, 0);

	for (const FScreenResolutionRHI& Resolution : AvailableResolutions)
	{
		const FIntPoint CandidateResolution(
			static_cast<int32>(Resolution.Width),
			static_cast<int32>(Resolution.Height)
		);

		if (CandidateResolution.X * CandidateResolution.Y >
			MaxMonitorResolution.X * MaxMonitorResolution.Y)
		{
			MaxMonitorResolution = CandidateResolution;
		}
	}

	TArray<FIntPoint> FilteredResolutions;

	for (const FScreenResolutionRHI& Resolution : AvailableResolutions)
	{
		const FIntPoint CandidateResolution(
			static_cast<int32>(Resolution.Width),
			static_cast<int32>(Resolution.Height)
		);

		if (!IsAllowedAspectRatioResolution(CandidateResolution))
		{
			continue;
		}

		if (CandidateResolution.X > MaxMonitorResolution.X ||
			CandidateResolution.Y > MaxMonitorResolution.Y)
		{
			continue;
		}

		FilteredResolutions.AddUnique(CandidateResolution);
	}

	FilteredResolutions.Sort(
		[](const FIntPoint& A, const FIntPoint& B)
		{
			if (A.X == B.X)
			{
				return A.Y < B.Y;
			}

			return A.X < B.X;
		}
	);

	for (const FIntPoint& Resolution : FilteredResolutions)
	{
		ComboBox->AddOption(MakeResolutionText(Resolution));
	}

	const FString CurrentResolutionText = MakeResolutionText(CurrentResolution);

	// 현재 해상도가 16:9 목록에 없을 수도 있으므로, 없으면 추가한다.
	// 그래야 옵션창을 열었을 때 현재 상태를 정확히 보여줄 수 있다.
	if (ComboBox->FindOptionIndex(CurrentResolutionText) == INDEX_NONE)
	{
		ComboBox->AddOption(CurrentResolutionText);
	}

	ComboBox->SetSelectedOption(CurrentResolutionText);
}

void UMetropiaOptionWidgetController::InitFullScreenCheckBox()
{
	UCheckBox* CheckBox = OptionFullScreenCheckBox.Get();
	if (!CheckBox)
	{
		return;
	}

	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings)
	{
		return;
	}

	const EWindowMode::Type CurrentMode = Settings->GetFullscreenMode();

	const bool bIsFullScreen =
		CurrentMode == EWindowMode::Fullscreen ||
		CurrentMode == EWindowMode::WindowedFullscreen;

	CheckBox->SetIsChecked(bIsFullScreen);
}

void UMetropiaOptionWidgetController::InitVolumeOption()
{
	const float CurrentVolume = UMetropiaSoundFunctionLibrary::GetMasterVolume(this);
	const bool bIsMuted = CurrentVolume <= 0.0f;

	// 0으로 저장된 상태에서 뮤트를 풀면 되돌릴 볼륨이 없으므로 최대값을 기본으로 둔다.
	PreMuteVolume = bIsMuted ? 1.0f : CurrentVolume;

	if (UCheckBox* MuteCheckBox = OptionMuteCheckBox.Get())
	{
		MuteCheckBox->SetIsChecked(bIsMuted);
	}

	if (UAnalogSlider* VolumeSlider = OptionVolumeSlider.Get())
	{
		VolumeSlider->SetIsEnabled(!bIsMuted);
	}

	// 슬라이더·텍스트 갱신과 사운드 믹스 적용을 한 경로로 처리한다.
	SetMasterVolume(CurrentVolume);
}

void UMetropiaOptionWidgetController::UpdateVolumeText(const float InVolume) const
{
	if (UTextBlock* VolumeText = OptionVolumeText.Get())
	{
		VolumeText->SetText(FText::AsNumber(FMath::RoundToInt(InVolume * 100.0f)));
	}
}

bool UMetropiaOptionWidgetController::IsMuted() const
{
	const UCheckBox* MuteCheckBox = OptionMuteCheckBox.Get();
	return MuteCheckBox && MuteCheckBox->IsChecked();
}

bool UMetropiaOptionWidgetController::IsAllowedAspectRatioResolution(const FIntPoint& Resolution) const
{
	if (Resolution.X <= 0 || Resolution.Y <= 0)
	{
		return false;
	}

	// 16:9
	if (Resolution.X * 9 == Resolution.Y * 16)
	{
		return true;
	}

	// 16:10
	// if (Resolution.X * 10 == Resolution.Y * 16)
	// {
	// 	return true;
	// }

	// 4:3
	// if (Resolution.X * 3 == Resolution.Y * 4)
	// {
	// 	return true;
	// }

	return false;
}

FString UMetropiaOptionWidgetController::MakeResolutionText(const FIntPoint& Resolution) const
{
	return FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y);
}

bool UMetropiaOptionWidgetController::ParseResolutionText(const FString& Text, FIntPoint& OutResolution) const
{
	FString Left;
	FString Right;

	if (!Text.Split(TEXT(" x "), &Left, &Right))
	{
		return false;
	}

	const int32 Width = FCString::Atoi(*Left);
	const int32 Height = FCString::Atoi(*Right);

	if (Width <= 0 || Height <= 0)
	{
		return false;
	}

	OutResolution = FIntPoint(Width, Height);
	return true;
}

void UMetropiaOptionWidgetController::HandleOptionResolutionSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (bIsInitializingOption)
	{
		return;
	}

	if (SelectionType == ESelectInfo::Direct)
	{
		return;
	}

	// 선택만으로는 적용하지 않고, 적용 버튼 표시 여부만 갱신한다.
	RefreshApplyResolutionButton();
}

void UMetropiaOptionWidgetController::HandleOptionFullScreenCheckStateChanged(bool bIsChecked)
{
	if (bIsInitializingOption)
	{
		return;
	}

	// 체크만으로는 적용하지 않고, 적용 버튼 표시 여부만 갱신한다.
	RefreshApplyResolutionButton();
}

void UMetropiaOptionWidgetController::HandleOptionApplyResolutionButtonClicked()
{
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings)
	{
		return;
	}

	if (const UComboBoxString* ComboBox = OptionResolutionComboBox.Get())
	{
		FIntPoint NewResolution;
		if (ParseResolutionText(ComboBox->GetSelectedOption(), NewResolution))
		{
			Settings->SetScreenResolution(NewResolution);
		}
	}

	// 체크 상태가 현재 모드와 같으면 건드리지 않아 WindowedFullscreen이 Fullscreen으로 바뀌는 것을 막는다.
	if (const UCheckBox* CheckBox = OptionFullScreenCheckBox.Get())
	{
		const bool bIsChecked = CheckBox->IsChecked();
		if (bIsChecked != IsFullScreenSettings(*Settings))
		{
			// 전용 전체화면은 창 모드 전환 시 D3D 디바이스 제거 크래시가 있어 창 모드 전체화면을 쓴다.
			Settings->SetFullscreenMode(bIsChecked ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
		}
	}

	ApplyGraphicsOptions();
	Settings->ApplyResolutionSettings(false);
	Settings->SaveSettings();

	RefreshApplyResolutionButton();
}

bool UMetropiaOptionWidgetController::IsFullScreenSettings(const UGameUserSettings& Settings)
{
	const EWindowMode::Type CurrentMode = Settings.GetFullscreenMode();
	return CurrentMode == EWindowMode::Fullscreen || CurrentMode == EWindowMode::WindowedFullscreen;
}

bool UMetropiaOptionWidgetController::HasPendingDisplayChange() const
{
	if (HasPendingGraphicsChange()) return true;
	const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings)
	{
		return false;
	}

	if (const UComboBoxString* ComboBox = OptionResolutionComboBox.Get())
	{
		FIntPoint SelectedResolution;
		if (ParseResolutionText(ComboBox->GetSelectedOption(), SelectedResolution) &&
			SelectedResolution != Settings->GetScreenResolution())
		{
			return true;
		}
	}

	if (const UCheckBox* CheckBox = OptionFullScreenCheckBox.Get())
	{
		if (CheckBox->IsChecked() != IsFullScreenSettings(*Settings))
		{
			return true;
		}
	}

	return false;
}

void UMetropiaOptionWidgetController::RefreshApplyResolutionButton()
{
	if (UMetropiaOptionButton* ApplyResolutionButton = OptionApplyResolutionButton.Get())
	{
		ApplyResolutionButton->SetVisibility(HasPendingDisplayChange()
			? ESlateVisibility::Visible
			: ESlateVisibility::Hidden);
	}
}

void UMetropiaOptionWidgetController::HandleOptionVolumeChanged(const float Value)
{
	// 뮤트 중에는 슬라이더 조작을 무시해 볼륨을 0으로 유지한다.
	if (bIsInitializingOption || IsMuted())
	{
		return;
	}

	SetMasterVolume(Value);
}

void UMetropiaOptionWidgetController::HandleOptionMuteCheckStateChanged(const bool bIsChecked)
{
	if (bIsInitializingOption)
	{
		return;
	}

	if (bIsChecked)
	{
		const float CurrentVolume = UMetropiaSoundFunctionLibrary::GetMasterVolume(this);
		PreMuteVolume = CurrentVolume > 0.0f ? CurrentVolume : 1.0f;
		SetMasterVolume(0.0f);
	}
	else
	{
		SetMasterVolume(PreMuteVolume);
	}

	// 뮤트 중에는 슬라이더를 잠가 0에서 움직이지 못하게 한다.
	if (UAnalogSlider* VolumeSlider = OptionVolumeSlider.Get())
	{
		VolumeSlider->SetIsEnabled(!bIsChecked);
	}
}

void UMetropiaOptionWidgetController::HandleOptionBackButtonClicked()
{
	RequestCloseOptionWidget();
}

void UMetropiaOptionWidgetController::HandleOptionGammaButtonClicked()
{
	UMetropiaOptionWidget* Widget = OptionWidget.Get();
	if (!Widget || !Widget->IsActivated())
	{
		return;
	}

	UCommonActivatableWidgetStack* PopupStack = Widget->GetPopupWidgetStack();
	if (!PopupStack || !Widget->GetGammaSettingsWidgetClass())
	{
		UE_LOG(LogTemp, Warning, TEXT("GammaButtonClicked: Popup stack or gamma widget class is not set."));
		return;
	}

	// 이미 열린 팝업 위에 중복으로 감마 설정을 추가하지 않는다.
	if (PopupStack->GetActiveWidget())
	{
		return;
	}

	PopupStack->AddWidget<UMetropiaGammaSettingsWidget>(Widget->GetGammaSettingsWidgetClass());
}

void UMetropiaOptionWidgetController::RequestCloseOptionWidget()
{
	UMetropiaOptionWidget* Widget = OptionWidget.Get();
	if (!Widget || !Widget->IsActivated()
		|| (ActiveOptionDialog.IsValid() && ActiveOptionDialog->IsActivated()))
	{
		return;
	}

	if (!HasPendingDisplayChange())
	{
		CloseOptionWidget();
		return;
	}

	UBaseWidget* BaseWidget = UMetropiaWidgetFunctionLibrary::GetBaseWidget(this);
	if (!BaseWidget)
	{
		return;
	}

	const TWeakObjectPtr<UMetropiaOptionWidget> RequestedOption = Widget;
	ActiveOptionDialog = BaseWidget->ShowSystemDialog(Widget->GetPopupWidgetStack(),
		NSLOCTEXT("SystemDialog", "ApplyDisplayChanges", "변경사항을 적용시키겠습니까?"),
		FSimpleDelegate::CreateWeakLambda(this, [this, RequestedOption]()
		{
			if (RequestedOption.IsValid() && OptionWidget == RequestedOption && RequestedOption->IsActivated())
			{
				HandleOptionApplyResolutionButtonClicked();
				CloseOptionWidget();
			}
		}),
		FSimpleDelegate::CreateWeakLambda(this, [this, RequestedOption]()
		{
			if (RequestedOption.IsValid() && OptionWidget == RequestedOption && RequestedOption->IsActivated())
			{
				DiscardPendingDisplayChange();
				CloseOptionWidget();
			}
		}));
}

void UMetropiaOptionWidgetController::DiscardPendingDisplayChange()
{
	// 풀에 보관된 옵션창을 다시 열어도 버린 선택값이 남지 않게 한다.
	TGuardValue<bool> InitializingGuard(bIsInitializingOption, true);
	InitResolutionComboBox();
	InitFullScreenCheckBox();
	InitGraphicsOptions();
	RefreshApplyResolutionButton();
}

void UMetropiaOptionWidgetController::CloseOptionWidget()
{
	if (UMetropiaSystemDialogWidget* Dialog = ActiveOptionDialog.Get())
	{
		Dialog->DeactivateWidget();
	}
	ActiveOptionDialog.Reset();
	if (UMetropiaOptionWidget* Widget = OptionWidget.Get())
	{
		Widget->DeactivateWidget();
	}
}

void UMetropiaOptionWidgetController::HandleOptionLobbyButtonClicked()
{
	if (LobbyLevel.IsNull())
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("LobbyButtonClicked::LobbyLevel Not Set!!"));
		return;
	}

	UGameplayStatics::OpenLevelBySoftObjectPtr(this, LobbyLevel, true);
}

void UMetropiaOptionWidgetController::HandleOptionExitButtonClicked()
{
	UMetropiaOptionWidget* Widget = OptionWidget.Get();
	if (!Widget || !Widget->IsActivated()
		|| (ActiveOptionDialog.IsValid() && ActiveOptionDialog->IsActivated()))
	{
		return;
	}

	UBaseWidget* BaseWidget = UMetropiaWidgetFunctionLibrary::GetBaseWidget(this);
	if (!BaseWidget)
	{
		return;
	}

	const TWeakObjectPtr<UMetropiaOptionWidget> RequestedOption = Widget;
	ActiveOptionDialog = BaseWidget->ShowSystemDialog(Widget->GetPopupWidgetStack(),
		NSLOCTEXT("SystemDialog", "ConfirmExit", "게임을 종료하시겠습니까?"),
		FSimpleDelegate::CreateWeakLambda(this, [this, RequestedOption]()
		{
			if (RequestedOption.IsValid() && OptionWidget == RequestedOption && RequestedOption->IsActivated())
			{
				RequestedOption->QuitGame_Implementation();
			}
		}));
	// 취소 콜백은 지정하지 않는다. 대화상자만 닫고 옵션 상태는 그대로 둔다.
}

void UMetropiaOptionWidgetController::HandleOptionWidgetActivated()
{
	// 장사·전투 레벨에서 ESC로 연 설정창은 게임을 멈춘다. 이미 다른 이유로 멈춰 있으면 건드리지 않는다.
	if (!IsInGamePlayerController() || UGameplayStatics::IsGamePaused(this))
	{
		return;
	}

	bPausedByOptionWidget = UGameplayStatics::SetGamePaused(this, true);
}

bool UMetropiaOptionWidgetController::IsInGamePlayerController() const
{
	return !Cast<AMetropiaIntroPlayerController>(GetOwner());
}

void UMetropiaOptionWidgetController::HandleOptionWidgetDeactivated()
{
	// 외부에서 옵션창을 내린 경우에도 그 옵션창의 확인창을 함께 정리한다.
	if (UMetropiaSystemDialogWidget* Dialog = ActiveOptionDialog.Get())
	{
		Dialog->DeactivateWidget();
	}
	ActiveOptionDialog.Reset();

	// 옵션창을 열 때 건 일시정지를 푼다.
	if (bPausedByOptionWidget)
	{
		bPausedByOptionWidget = false;
		UGameplayStatics::SetGamePaused(this, false);
	}

	// 옵션창을 열 때 꺼둔 전투 조준 추적을 되돌린다.
	// 전투 캐릭터가 없는 인트로 화면에서는 내부에서 무시된다.
	UMetropiaWidgetFunctionLibrary::SetCombatChaseComponent(this, true);

	// 타이틀 화면(AMetropiaIntroPlayerController)은 UI 전용 입력을 유지해야 하므로
	// 인게임 PC일 때만 GameAndUI로 되돌려 마우스 클릭이 게임으로 다시 전달되게 한다.
	if (!IsInGamePlayerController())
	{
		return;
	}

	if (UMetropiaSystemWidgetController* SystemWidgetController =
		UMetropiaWidgetFunctionLibrary::GetWidgetControllerComponent(this))
	{
		SystemWidgetController->SetInputMode(EMetropiaInputMode::GameAndUI);
	}
}

void UMetropiaOptionWidgetController::InitGraphicsOptions()
{
	UMetropiaOptionWidget* Widget = OptionWidget.Get();
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Widget || !Settings) return;
	TGuardValue<bool> Guard(bIsInitializingOption, true);
	for (const auto& Binding : MetropiaGraphicsBindings)
		if (UComboBoxString* C = Cast<UComboBoxString>(Widget->FindOptionControl(Binding.WidgetName)))
		{
			C->ClearOptions();
			for (const TCHAR* Label : { TEXT("낮음"), TEXT("보통"), TEXT("높음"), TEXT("매우 높음"), TEXT("시네마틱") }) C->AddOption(Label);
			C->SetSelectedIndex((Settings->*Binding.Get)());
			C->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleGraphicsSelectionChanged);
		}
	if (UComboBoxString* C = Cast<UComboBoxString>(Widget->FindOptionControl(TEXT("ComboBox_GraphicsAntiAliasing"))))
	{
		C->ClearOptions();
		for (const auto& Option : MetropiaAntiAliasingOptions)
			if (UMetropiaGraphicsQualitySubsystem::IsAntiAliasingMethodSupported(Option.Method))
			{
				C->AddOption(Option.Label);
				if (Option.Method == UMetropiaGraphicsQualitySubsystem::GetAntiAliasingMethod()) C->SetSelectedOption(Option.Label);
			}
		C->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleGraphicsSelectionChanged);
	}
	if (UCheckBox* C = Cast<UCheckBox>(Widget->FindOptionControl(TEXT("CheckBox_GraphicsVSync"))))
	{
		C->SetIsChecked(Settings->IsVSyncEnabled());
		C->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandleGraphicsCheckChanged);
	}
	if (UComboBoxString* C = Cast<UComboBoxString>(Widget->FindOptionControl(TEXT("ComboBox_GraphicsFPS"))))
	{
		C->ClearOptions();
		for (const TCHAR* Label : { TEXT("제한 없음"), TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144"), TEXT("165"), TEXT("240") }) C->AddOption(Label);
		const float FPS = Settings->GetFrameRateLimit();
		const FString Current = FPS <= 0.f ? TEXT("제한 없음") : FString::SanitizeFloat(FPS, 0);
		if (C->FindOptionIndex(Current) == INDEX_NONE) C->AddOption(Current);
		C->SetSelectedOption(Current);
		C->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleGraphicsSelectionChanged);
	}
	if (USlider* Slider = Cast<USlider>(Widget->FindOptionControl(TEXT("Slider_GraphicsScale"))))
	{
		float N, Scale, Min, Max;
		Settings->GetResolutionScaleInformationEx(N, Scale, Min, Max);
		Slider->SetMinValue(Min); Slider->SetMaxValue(Max); Slider->SetStepSize(1.f);
		Slider->SetValue(Scale);
		Slider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleGraphicsScaleChanged);
		HandleGraphicsScaleChanged(Scale);
	}
	if (UButton* B = Cast<UButton>(Widget->FindOptionControl(TEXT("Button_TabGeneral")))) B->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleGeneralTabClicked);
	if (UButton* B = Cast<UButton>(Widget->FindOptionControl(TEXT("Button_TabGraphics")))) B->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleGraphicsTabClicked);
}

int32 UMetropiaOptionWidgetController::GetSelectedAntiAliasingMethod() const
{
	const UMetropiaOptionWidget* Widget = OptionWidget.Get();
	if (Widget)
		if (const auto* Combo = Cast<UComboBoxString>(Widget->FindOptionControl(TEXT("ComboBox_GraphicsAntiAliasing"))))
			for (const auto& Option : MetropiaAntiAliasingOptions)
				if (Combo->GetSelectedOption() == Option.Label) return Option.Method;
	return INDEX_NONE;
}

void UMetropiaOptionWidgetController::UnbindGraphicsEvents()
{
	UMetropiaOptionWidget* Widget = OptionWidget.Get();
	if (!Widget) return;
	for (const auto& Binding : MetropiaGraphicsBindings)
		if (auto* C = Cast<UComboBoxString>(Widget->FindOptionControl(Binding.WidgetName))) C->OnSelectionChanged.RemoveDynamic(this, &ThisClass::HandleGraphicsSelectionChanged);
	if (auto* C = Cast<UComboBoxString>(Widget->FindOptionControl(TEXT("ComboBox_GraphicsAntiAliasing")))) C->OnSelectionChanged.RemoveDynamic(this, &ThisClass::HandleGraphicsSelectionChanged);
	if (auto* C = Cast<UComboBoxString>(Widget->FindOptionControl(TEXT("ComboBox_GraphicsFPS")))) C->OnSelectionChanged.RemoveDynamic(this, &ThisClass::HandleGraphicsSelectionChanged);
	if (auto* C = Cast<UCheckBox>(Widget->FindOptionControl(TEXT("CheckBox_GraphicsVSync")))) C->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandleGraphicsCheckChanged);
	if (auto* C = Cast<USlider>(Widget->FindOptionControl(TEXT("Slider_GraphicsScale")))) C->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleGraphicsScaleChanged);
	if (auto* B = Cast<UButton>(Widget->FindOptionControl(TEXT("Button_TabGeneral")))) B->OnClicked.RemoveDynamic(this, &ThisClass::HandleGeneralTabClicked);
	if (auto* B = Cast<UButton>(Widget->FindOptionControl(TEXT("Button_TabGraphics")))) B->OnClicked.RemoveDynamic(this, &ThisClass::HandleGraphicsTabClicked);
}

bool UMetropiaOptionWidgetController::HasPendingGraphicsChange() const
{
	const UMetropiaOptionWidget* Widget = OptionWidget.Get();
	const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Widget || !Settings) return false;
	const int32 SelectedMethod = GetSelectedAntiAliasingMethod();
	if (SelectedMethod != INDEX_NONE && SelectedMethod != UMetropiaGraphicsQualitySubsystem::GetAntiAliasingMethod()) return true;
	for (const auto& Binding : MetropiaGraphicsBindings)
		if (const auto* C = Cast<UComboBoxString>(Widget->FindOptionControl(Binding.WidgetName)))
			if (C->GetSelectedIndex() >= 0 && C->GetSelectedIndex() != (Settings->*Binding.Get)()) return true;
	if (const auto* C = Cast<UCheckBox>(Widget->FindOptionControl(TEXT("CheckBox_GraphicsVSync"))))
		if (C->IsChecked() != Settings->IsVSyncEnabled()) return true;
	if (const auto* C = Cast<UComboBoxString>(Widget->FindOptionControl(TEXT("ComboBox_GraphicsFPS"))))
		if (!FMath::IsNearlyEqual(FCString::Atof(*C->GetSelectedOption()), Settings->GetFrameRateLimit())) return true;
	if (const auto* Slider = Cast<USlider>(Widget->FindOptionControl(TEXT("Slider_GraphicsScale"))))
	{
		float N, Scale, Min, Max;
		Settings->GetResolutionScaleInformationEx(N, Scale, Min, Max);
		if (!FMath::IsNearlyEqual(Slider->GetValue(), Scale, 0.1f)) return true;
	}
	return false;
}

void UMetropiaOptionWidgetController::ApplyGraphicsOptions()
{
	UMetropiaOptionWidget* Widget = OptionWidget.Get();
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Widget || !Settings || !HasPendingGraphicsChange()) return;
	// 자동 해상도 보정이 사용자가 적용한 값을 다시 덮지 않게 한다.
	if (UGameInstance* GI = Widget->GetGameInstance())
		if (auto* Subsystem = GI->GetSubsystem<UMetropiaGraphicsQualitySubsystem>())
		{
			Subsystem->UseManualGraphicsSettings();
			const int32 Method = GetSelectedAntiAliasingMethod();
			if (Method != INDEX_NONE)
			{
				Subsystem->SetAntiAliasingMethod(Method);
				// 방식이 켜져 있을 때 품질 0 때문에 AA가 꺼지지 않게 한다.
				if (Method != 0 && Settings->GetAntiAliasingQuality() == 0) Settings->SetAntiAliasingQuality(2);
			}
		}
	for (const auto& Binding : MetropiaGraphicsBindings)
		if (const auto* C = Cast<UComboBoxString>(Widget->FindOptionControl(Binding.WidgetName)))
			if (C->GetSelectedIndex() >= 0) (Settings->*Binding.Set)(C->GetSelectedIndex());
	if (const auto* C = Cast<UCheckBox>(Widget->FindOptionControl(TEXT("CheckBox_GraphicsVSync")))) Settings->SetVSyncEnabled(C->IsChecked());
	if (const auto* C = Cast<UComboBoxString>(Widget->FindOptionControl(TEXT("ComboBox_GraphicsFPS")))) Settings->SetFrameRateLimit(FCString::Atof(*C->GetSelectedOption()));
	if (const auto* Slider = Cast<USlider>(Widget->FindOptionControl(TEXT("Slider_GraphicsScale")))) Settings->SetResolutionScaleValueEx(Slider->GetValue());
	Settings->ApplyNonResolutionSettings();
}

void UMetropiaOptionWidgetController::HandleGraphicsSelectionChanged(FString Item, ESelectInfo::Type Type)
{
	if (!bIsInitializingOption) RefreshApplyResolutionButton();
}

void UMetropiaOptionWidgetController::HandleGraphicsCheckChanged(bool bChecked)
{
	if (!bIsInitializingOption) RefreshApplyResolutionButton();
}

void UMetropiaOptionWidgetController::HandleGraphicsScaleChanged(float Value)
{
	if (UMetropiaOptionWidget* Widget = OptionWidget.Get())
	{
		if (auto* Label = Cast<UTextBlock>(Widget->FindOptionControl(TEXT("Text_GraphicsScale")))) Label->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), Value)));
		if (auto* Bar = Cast<UProgressBar>(Widget->FindOptionControl(TEXT("ProgressBar_GraphicsScale")))) Bar->SetPercent(Value / 100.f);
	}
	if (!bIsInitializingOption) RefreshApplyResolutionButton();
}

void UMetropiaOptionWidgetController::HandleGeneralTabClicked()
{
	if (auto* Widget = OptionWidget.Get()) Widget->SelectOptionTab(0);
}

void UMetropiaOptionWidgetController::HandleGraphicsTabClicked()
{
	if (auto* Widget = OptionWidget.Get()) Widget->SelectOptionTab(1);
}
