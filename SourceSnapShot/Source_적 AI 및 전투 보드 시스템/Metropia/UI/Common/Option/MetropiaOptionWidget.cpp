#include "MetropiaOptionWidget.h"

#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "GameFramework/GameUserSettings.h"
#include "DynamicRHI.h"

void UMetropiaOptionWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	bIsInitializingOption = true;
	
	InitResolutionComoboBox();
	InitFullScreenCheckBox();

	bIsInitializingOption = false;

	if (ComboBoxString_Resolution)
	{
		ComboBoxString_Resolution->OnSelectionChanged.RemoveAll(this);
		ComboBoxString_Resolution->OnSelectionChanged.AddDynamic(
			this,
			&UMetropiaOptionWidget::OnResolutionSelectionChanged
		);
	}

	if (CheckBox_FullScreen)
	{
		CheckBox_FullScreen->OnCheckStateChanged.RemoveAll(this);
		CheckBox_FullScreen->OnCheckStateChanged.AddDynamic(
			this,
			&UMetropiaOptionWidget::OnFullScreenCheckStateChanged
		);
	}
}

void UMetropiaOptionWidget::OnResolutionSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (bIsInitializingOption)
	{
		return;
	}

	if (SelectionType == ESelectInfo::Direct)
	{
		return;
	}

	FIntPoint NewResolution;
	if (!ParseResolutionText(SelectedItem, NewResolution))
	{
		return;
	}

	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings)
	{
		return;
	}

	Settings->SetScreenResolution(NewResolution);
	Settings->ApplyResolutionSettings(false);
	Settings->SaveSettings();
}

void UMetropiaOptionWidget::OnFullScreenCheckStateChanged(bool bIsChecked)
{
	if (bIsInitializingOption)
	{
		return;
	}

	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings)
	{
		return;
	}

	const EWindowMode::Type NewWindowMode = bIsChecked
		? EWindowMode::Fullscreen
		: EWindowMode::Windowed;

	Settings->SetFullscreenMode(NewWindowMode);
	Settings->ApplyResolutionSettings(false);
	Settings->SaveSettings();
}

void UMetropiaOptionWidget::InitResolutionComoboBox()
{
	if (!ComboBoxString_Resolution)
	{
		return;
	}

	ComboBoxString_Resolution->ClearOptions();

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
		ComboBoxString_Resolution->AddOption(CurrentResolutionText);
		ComboBoxString_Resolution->SetSelectedOption(CurrentResolutionText);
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
		ComboBoxString_Resolution->AddOption(MakeResolutionText(Resolution));
	}

	const FString CurrentResolutionText = MakeResolutionText(CurrentResolution);

	// 현재 해상도가 16:9 목록에 없을 수도 있으므로, 없으면 추가한다.
	// 그래야 옵션창을 열었을 때 현재 상태를 정확히 보여줄 수 있다.
	if (ComboBoxString_Resolution->FindOptionIndex(CurrentResolutionText) == INDEX_NONE)
	{
		ComboBoxString_Resolution->AddOption(CurrentResolutionText);
	}

	ComboBoxString_Resolution->SetSelectedOption(CurrentResolutionText);
}

void UMetropiaOptionWidget::InitFullScreenCheckBox()
{
	if (!CheckBox_FullScreen)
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

	CheckBox_FullScreen->SetIsChecked(bIsFullScreen);
}

bool UMetropiaOptionWidget::IsAllowedAspectRatioResolution(const FIntPoint& Resolution) const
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

FString UMetropiaOptionWidget::MakeResolutionText(const FIntPoint& Resolution) const
{
	return FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y);
}

bool UMetropiaOptionWidget::ParseResolutionText(const FString& Text, FIntPoint& OutResolution) const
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
