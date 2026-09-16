#include "MetropiaHitVignetteComponent.h"

#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

UMetropiaHitVignetteComponent::UMetropiaHitVignetteComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

float UMetropiaHitVignetteComponent::ComputeHitFlashIntensity(float ElapsedTime, float PulseDuration)
{
	if (PulseDuration <= 0.f)
	{
		return 0.f;
	}

	if (ElapsedTime <= 0.f)
	{
		return 1.f;
	}

	if (ElapsedTime >= PulseDuration)
	{
		return 0.f;
	}

	return 1.f - (ElapsedTime / PulseDuration);
}

void UMetropiaHitVignetteComponent::TriggerHitFlash()
{
	if (!IsValid(HitVignetteMPC))
	{
		return;
	}

	ElapsedSincePulseStart = 0.f;
	bPulseActive = true;
	SetComponentTickEnabled(true);
}

void UMetropiaHitVignetteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bPulseActive || !IsValid(HitVignetteMPC))
	{
		return;
	}

	ElapsedSincePulseStart += DeltaTime;
	const float Intensity = ComputeHitFlashIntensity(ElapsedSincePulseStart, PulseDuration);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), HitVignetteMPC, IntensityParamName, Intensity);

	if (ElapsedSincePulseStart >= PulseDuration)
	{
		bPulseActive = false;
		SetComponentTickEnabled(false);
	}
}
