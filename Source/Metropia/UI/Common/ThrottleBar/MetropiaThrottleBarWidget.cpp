/*
* [260812] 범용 원형 스로틀바 뷰 모델 작성: 스타일/아웃라인/Progress 보간 추가
*/

#include "MetropiaThrottleBarWidget.h"

#include "Components/Image.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

// 머티리얼 파라미터 이름. 이름이 틀리면 Set...ParameterValue가 조용히 무시된다
namespace MetropiaThrottleBarParams
{
	// M_ThrottleBG / M_ThrottleBar 공통
	const FName Radius(TEXT("Radius"));
	const FName Thickness(TEXT("Thickness"));
	const FName FillColor(TEXT("FillColor"));

	// M_ThrottleBar 전용 채움 비율
	const FName Progress(TEXT("Progress"));

	// 보간 타이머 주기(60Hz)
	constexpr float InterpolationInterval = 1.0f / 60.0f;

	// 목표값 도달 판정 허용 오차
	constexpr float SnapTolerance = 0.001f;
}

void UMetropiaThrottleBarWidget::CalcProgressRingGeometry(const float InThickness, const float InOutlineThickness, float& OutThickness)
{
	// 음수 아웃라인은 0으로 취급해 링이 커지지 않게 한다
	const float Outline = FMath::Max(InOutlineThickness, 0.0f);

	// 링 폭은 안팎 양쪽이 깎이므로 2배만큼 줄어든다
	OutThickness = FMath::Max(InThickness - Outline * 2.0f, 0.0f);
}

void UMetropiaThrottleBarWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	CacheMaterials();

	if (IsDesignTime())
	{
		DisplayProgress = FMath::Clamp(Progress, 0.0f, 1.0f);
	}

	ApplyStyle();
	ApplyProgress();
}

void UMetropiaThrottleBarWidget::NativeDestruct()
{
	StopInterpolationTimer();

	Super::NativeDestruct();
}

void UMetropiaThrottleBarWidget::CacheMaterials()
{
	// GetDynamicMaterial은 브러시에 MID가 이미 물려 있으면 그것을 그대로 돌려준다
	if (IsValid(Image_BG.Get()))
	{
		BGMID = Image_BG->GetDynamicMaterial();
	}

	if (IsValid(Image_ProgressBar.Get()))
	{
		ProgressMID = Image_ProgressBar->GetDynamicMaterial();
	}
}

void UMetropiaThrottleBarWidget::ApplyStyle()
{
	if (BGMID)
	{
		BGMID->SetScalarParameterValue(MetropiaThrottleBarParams::Radius, Radius);
		BGMID->SetScalarParameterValue(MetropiaThrottleBarParams::Thickness, Thickness);
		BGMID->SetVectorParameterValue(MetropiaThrottleBarParams::FillColor, BGColor);
	}

	if (ProgressMID)
	{
		float ProgressThickness = 0.0f;
		CalcProgressRingGeometry(Thickness, OutlineThickness, ProgressThickness);

		ProgressMID->SetScalarParameterValue(MetropiaThrottleBarParams::Radius, Radius);
		ProgressMID->SetScalarParameterValue(MetropiaThrottleBarParams::Thickness, ProgressThickness);
		ProgressMID->SetVectorParameterValue(MetropiaThrottleBarParams::FillColor, FillColor);
	}
}

void UMetropiaThrottleBarWidget::SetProgress(const float InProgress)
{
	Progress = FMath::Clamp(InProgress, 0.0f, 1.0f);

	if (!bInterpolate)
	{
		StopInterpolationTimer();
		DisplayProgress = Progress;
		ApplyProgress();
		return;
	}

	StartInterpolationTimer();
}

float UMetropiaThrottleBarWidget::GetProgress() const
{
	return Progress;
}

void UMetropiaThrottleBarWidget::ApplyProgress()
{
	if (ProgressMID)
	{
		ProgressMID->SetScalarParameterValue(MetropiaThrottleBarParams::Progress, FMath::Clamp(DisplayProgress, 0.0f, 1.0f));
	}
}

void UMetropiaThrottleBarWidget::StartInterpolationTimer()
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || World->GetTimerManager().IsTimerActive(InterpolationTimerHandle))
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		InterpolationTimerHandle,
		this,
		&ThisClass::UpdateInterpolation,
		MetropiaThrottleBarParams::InterpolationInterval,
		true);
}

void UMetropiaThrottleBarWidget::StopInterpolationTimer()
{
	UWorld* World = GetWorld();
	if (IsValid(World) && InterpolationTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(InterpolationTimerHandle);
	}
}

void UMetropiaThrottleBarWidget::UpdateInterpolation()
{
	const UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		StopInterpolationTimer();
		return;
	}

	DisplayProgress = FMath::FInterpTo(DisplayProgress, Progress, World->GetDeltaSeconds(), InterpSpeed);

	if (FMath::IsNearlyEqual(DisplayProgress, Progress, MetropiaThrottleBarParams::SnapTolerance))
	{
		DisplayProgress = Progress;
		ApplyProgress();
		StopInterpolationTimer();
		return;
	}

	ApplyProgress();
}
