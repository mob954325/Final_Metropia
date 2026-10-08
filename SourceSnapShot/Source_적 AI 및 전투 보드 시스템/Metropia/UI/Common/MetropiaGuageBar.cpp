// Fill out your copyright notice in the Description page of Project Settings.


#include "MetropiaGuageBar.h"

#include "Components/ProgressBar.h"
#include "Engine/World.h"

void UMetropiaGuageBar::NativeConstruct()
{
	Super::NativeConstruct();

	if (IsValid(GuageBar.Get()))
	{
		CurrentValue = FMath::Clamp(GuageBar->GetPercent(), 0.0f, 1.0f);
		TargetValue = CurrentValue;
		ApplyGuagePercent(CurrentValue);
	}
}

void UMetropiaGuageBar::NativeDestruct()
{
	StopGuageInterpolationTimer();

	Super::NativeDestruct();
}

void UMetropiaGuageBar::SetValue(const float Value)
{
	TargetValue = FMath::Clamp(Value, 0.0f, 1.0f);

	if (!IsValid(GuageBar.Get()))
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

float UMetropiaGuageBar::GetValue() const
{
	return TargetValue;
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
	if (!IsValid(GuageBar.Get()))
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
	if (IsValid(GuageBar.Get()))
	{
		GuageBar->SetPercent(FMath::Clamp(Value, 0.0f, 1.0f));
	}
}

float UMetropiaGuageBar::GetGuageInterpolationTimerInterval() const
{
	return 1.0f / 60.0f;
}

float UMetropiaGuageBar::GetGuageSnapTolerance() const
{
	return 0.001f;
}
