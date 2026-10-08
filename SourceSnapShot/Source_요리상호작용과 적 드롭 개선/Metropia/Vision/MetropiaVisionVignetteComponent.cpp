#include "MetropiaVisionVignetteComponent.h"

#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

UMetropiaVisionVignetteComponent::UMetropiaVisionVignetteComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

bool UMetropiaVisionVignetteComponent::ShouldUpdateVisionMPC(const UMaterialParameterCollection* InVisionMPC)
{
	return InVisionMPC != nullptr;
}

void UMetropiaVisionVignetteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!ShouldUpdateVisionMPC(VisionMPC))
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), VisionMPC, PlayerLocationParamName, FLinearColor(Owner->GetActorLocation()));
	UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), VisionMPC, PlayerForwardParamName, FLinearColor(Owner->GetActorForwardVector()));
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), VisionMPC, FieldOfViewHalfAngleDegreesParamName, FieldOfViewHalfAngleDegrees);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), VisionMPC, CloseRangeAlwaysVisibleRadiusParamName, CloseRangeAlwaysVisibleRadius);
}
