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

FVector UMetropiaVisionVignetteComponent::ComputeConeApexLocation(const FVector& OwnerLocation, const FVector& OwnerForward, float ForwardOffset)
{
	return OwnerLocation + OwnerForward.GetSafeNormal() * ForwardOffset;
}

FVector UMetropiaVisionVignetteComponent::GetConeApexLocation() const
{
	const AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return FVector::ZeroVector;
	}

	return ComputeConeApexLocation(Owner->GetActorLocation(), Owner->GetActorForwardVector(), ConeApexForwardOffset);
}

bool UMetropiaVisionVignetteComponent::HasVectorParameter(const UMaterialParameterCollection* InVisionMPC, FName ParameterName)
{
	if (InVisionMPC == nullptr)
	{
		return false;
	}

	for (const FCollectionVectorParameter& Parameter : InVisionMPC->VectorParameters)
	{
		if (Parameter.ParameterName == ParameterName)
		{
			return true;
		}
	}

	return false;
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

	// 거리 비네트(Radius/Falloff)와 근접 항상보임(InnerRadius)은 PlayerLocation을 중심으로 그대로 두고,
	// 부채꼴 각도 항만 이 ConeApex를 쓴다. MPC_Vision에 ConeApex가 아직 없으면 조용히 건너뛴다.
	if (HasVectorParameter(VisionMPC, ConeApexParamName))
	{
		UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), VisionMPC, ConeApexParamName, FLinearColor(GetConeApexLocation()));
	}
}
