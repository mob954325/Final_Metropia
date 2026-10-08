/*
* [260922] UMetropiaSystemWidgetController에 있던 옵션 위젯 작동 로직을 전용 컨트롤러로 분리
* [260922] 마스터 볼륨 조절과 뮤트 체크박스 처리 추가
* [260922] 옵션 위젯이 닫히면 전투 조준 추적을 다시 켜도록 추가
* [260923] 인게임 PC일 때 옵션 위젯이 닫히면 입력 모드를 GameAndUI로 복구
* [260930] 로비 버튼 클릭 시 LobbyLevel로 이동, 미지정이면 PrintStringWithClass로 오류 출력
* [261002] 해상도·전체화면 변경 즉시 적용 제거, 변경 시 적용 버튼(Visible)을 눌러야 적용·저장
* [261006] 해상도 1920x1080 전체화면 고정에 따라 해상도 콤보박스·전체화면 체크박스 비활성화
* @date 2026-09-22
* @date 2026-09-23
* @date 2026-09-30
* @date 2026-10-02
* @date 2026-10-06
*/

#include "MetropiaOptionWidgetController.h"

#include "AnalogSlider.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/TextBlock.h"
#include "DynamicRHI.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Player/Intro/MetropiaIntroPlayerController.h"
#include "Metropia/UI/Common/Option/MetropiaOptionWidget.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "Metropia/UI/Overlay/OptionMenu/MetropiaOptionButton.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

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
	UMetropiaOptionButton* InApplyResolutionButton)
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

	bIsInitializingOption = true;
	InitResolutionComboBox();
	InitFullScreenCheckBox();
	InitVolumeOption();
	bIsInitializingOption = false;

	// 해상도·전체화면은 게임 인스턴스에서 1920x1080 전체화면으로 고정하므로 옵션에서 변경할 수 없게 막는다.
	if (UComboBoxString* ComboBox = OptionResolutionComboBox.Get())
	{
		ComboBox->SetIsEnabled(false);
	}

	if (UCheckBox* CheckBox = OptionFullScreenCheckBox.Get())
	{
		CheckBox->SetIsEnabled(false);
	}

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
			Settings->SetFullscreenMode(bIsChecked ? EWindowMode::Fullscreen : EWindowMode::Windowed);
		}
	}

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
	if (UMetropiaOptionWidget* Widget = OptionWidget.Get())
	{
		Widget->ResumeWidget_Implementation();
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
	if (UMetropiaOptionWidget* Widget = OptionWidget.Get())
	{
		Widget->QuitGame_Implementation();
	}
}

void UMetropiaOptionWidgetController::HandleOptionWidgetDeactivated()
{
	// 옵션창을 열 때 꺼둔 전투 조준 추적을 되돌린다.
	// 전투 캐릭터가 없는 인트로 화면에서는 내부에서 무시된다.
	UMetropiaWidgetFunctionLibrary::SetCombatChaseComponent(this, true);

	// 타이틀 화면(AMetropiaIntroPlayerController)은 UI 전용 입력을 유지해야 하므로
	// 인게임 PC일 때만 GameAndUI로 되돌려 마우스 클릭이 게임으로 다시 전달되게 한다.
	if (Cast<AMetropiaIntroPlayerController>(GetOwner()))
	{
		return;
	}

	if (UMetropiaSystemWidgetController* SystemWidgetController =
		UMetropiaWidgetFunctionLibrary::GetWidgetControllerComponent(this))
	{
		SystemWidgetController->SetInputMode(EMetropiaInputMode::GameAndUI);
	}
}
