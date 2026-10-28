/*
* [260927] 게이지 종횡비 수동 크기 입력과 자동 크기 옵션 추가
* @date 2026-09-27
*/

/*
* [260927] 외부 위젯에서 채움 색상을 즉시 갱신하는 함수 추가
* @date 2026-09-27
*/

/*
* [260918] UProgressBar를 UImage 머티리얼 기반 게이지 표현으로 전환
* @date 2026-09-18
*/

#include "MetropiaGuageBar.h"

#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

const FName UMetropiaGuageBar::ProgressParam(TEXT("Progress"));
const FName UMetropiaGuageBar::AspectRatioParam(TEXT("AspectRatio"));
const FName UMetropiaGuageBar::FillColorParam(TEXT("FillColor"));
const FName UMetropiaGuageBar::BGColorParam(TEXT("BGColor"));
const FName UMetropiaGuageBar::OutlineColorParam(TEXT("OutlineColor"));
const FName UMetropiaGuageBar::SmoothParam(TEXT("Smooth"));
const FName UMetropiaGuageBar::OutlineThickParam(TEXT("OutlineThick"));

void UMetropiaGuageBar::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsValid(GuageImage))
	{
		GuageMID = GuageImage->GetDynamicMaterial();
	}

	ApplyGuageMaterialStyle();
}

void UMetropiaGuageBar::NativeConstruct()
{
	Super::NativeConstruct();

	if (!IsValid(GuageMID) && IsValid(GuageImage))
	{
		GuageMID = GuageImage->GetDynamicMaterial();
	}

	CurrentValue = FMath::Clamp(CurrentValue, 0.0f, 1.0f);
	TargetValue = CurrentValue;
	ApplyGuageMaterialStyle();
	ApplyGuagePercent(CurrentValue);
}

void UMetropiaGuageBar::NativeDestruct()
{
	StopGuageInterpolationTimer();

	Super::NativeDestruct();
}

void UMetropiaGuageBar::SetValue(const float Value)
{
	TargetValue = FMath::Clamp(Value, 0.0f, 1.0f);

	if (!IsValid(GuageImage) || !IsValid(GuageMID))
	{
		CurrentValue = TargetValue;
		StopGuageInterpolationTimer();
		return;
	}

	if (GuageSpeed <= 0.0f || FMath::IsNearlyEqual(CurrentValue, TargetValue, GetGuageSnapTolerance()))
	{
		CurrentValue = TargetValue;
		ApplyGuagePercent(CurrentValue);
		StopGuageInterpolationTimer();
		return;
	}

	StartGuageInterpolationTimer();
}

void UMetropiaGuageBar::SetValueImmediate(const float Value)
{
	TargetValue = FMath::Clamp(Value, 0.0f, 1.0f);
	CurrentValue = TargetValue;
	StopGuageInterpolationTimer();
	ApplyGuagePercent(CurrentValue);
}

float UMetropiaGuageBar::GetValue() const
{
	return TargetValue;
}

void UMetropiaGuageBar::SetFillColor(FLinearColor InFillColor)
{
	FillColor = InFillColor;
	if (IsValid(GuageMID))
	{
		GuageMID->SetVectorParameterValue(FillColorParam, FillColor);
	}
}

void UMetropiaGuageBar::StartGuageInterpolationTimer()
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || World->GetTimerManager().IsTimerActive(GuageInterpolationTimerHandle))
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		GuageInterpolationTimerHandle,
		this,
		&ThisClass::UpdateGuageInterpolation,
		GetGuageInterpolationTimerInterval(),
		true);
}

void UMetropiaGuageBar::StopGuageInterpolationTimer()
{
	UWorld* World = GetWorld();
	if (IsValid(World) && GuageInterpolationTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(GuageInterpolationTimerHandle);
	}
}

void UMetropiaGuageBar::UpdateGuageInterpolation()
{
	if (!IsValid(GuageImage) || !IsValid(GuageMID))
	{
		StopGuageInterpolationTimer();
		return;
	}

	UWorld* World = GetWorld();
	const float DeltaTime = IsValid(World) ? World->GetDeltaSeconds() : GetGuageInterpolationTimerInterval();

	CurrentValue = FMath::FInterpTo(CurrentValue, TargetValue, DeltaTime, GuageSpeed);
	if (FMath::IsNearlyEqual(CurrentValue, TargetValue, GetGuageSnapTolerance()))
	{
		CurrentValue = TargetValue;
		ApplyGuagePercent(CurrentValue);
		StopGuageInterpolationTimer();
		return;
	}

	ApplyGuagePercent(CurrentValue);
}

void UMetropiaGuageBar::ApplyGuagePercent(const float Value)
{
	if (IsValid(GuageMID))
	{
		GuageMID->SetScalarParameterValue(ProgressParam, FMath::Clamp(Value, 0.0f, 1.0f));
	}
}

void UMetropiaGuageBar::ApplyGuageMaterialStyle()
{
	if (!IsValid(GuageMID) || !IsValid(GuageImage))
	{
		return;
	}

	GuageMID->SetVectorParameterValue(FillColorParam, FillColor);
	GuageMID->SetVectorParameterValue(BGColorParam, BGColor);
	GuageMID->SetVectorParameterValue(OutlineColorParam, OutlineColor);
	GuageMID->SetScalarParameterValue(SmoothParam, Smooth);
	GuageMID->SetScalarParameterValue(OutlineThickParam, OutlineThick);

	UpdateGuageAspectRatio();
}

void UMetropiaGuageBar::UpdateGuageAspectRatio()
{
	if (!IsValid(GuageMID) || !IsValid(GuageImage))
	{
		return;
	}

	FVector2D GuageSize(Width, Height);
	if (bAutoSize)
	{
		const UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(GuageImage->Slot);
		GuageSize = CanvasSlot ? CanvasSlot->GetSize() : GuageImage->GetCachedGeometry().GetLocalSize();
	}

	if (!bAutoSize && (GuageSize.X <= 0.0f || GuageSize.Y <= 0.0f))
	{
		return;
	}

	const float AspectRatio = GuageSize.Y > 0.0f ? GuageSize.X / GuageSize.Y : 1.0f;
	GuageMID->SetScalarParameterValue(AspectRatioParam, AspectRatio);
}

float UMetropiaGuageBar::GetGuageInterpolationTimerInterval() const
{
	return 1.0f / 60.0f;
}

float UMetropiaGuageBar::GetGuageSnapTolerance() const
{
	return 0.001f;
}
