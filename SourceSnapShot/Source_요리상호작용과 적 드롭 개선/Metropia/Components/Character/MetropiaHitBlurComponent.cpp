#include "MetropiaHitBlurComponent.h"

#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

UMetropiaHitBlurComponent::UMetropiaHitBlurComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

float UMetropiaHitBlurComponent::ComputeDecayedIntensity(float ElapsedSinceTrigger, float DecayDuration)
{
	if (DecayDuration <= 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(1.0f - ElapsedSinceTrigger / DecayDuration, 0.0f, 1.0f);
}

void UMetropiaHitBlurComponent::TriggerHitBlur()
{
	TimeSinceTrigger = 0.f;
	SetComponentTickEnabled(true);
}

void UMetropiaHitBlurComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TimeSinceTrigger += DeltaTime;
	const float Intensity = ComputeDecayedIntensity(TimeSinceTrigger, DecayDuration);

	if (HitBlurMPC)
	{
		UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), HitBlurMPC, IntensityParamName, Intensity);
	}

	if (Intensity <= 0.f)
	{
		SetComponentTickEnabled(false);
	}
}
