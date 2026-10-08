/*
* [260929] Radius 덮어쓰기 값이 있으면 매 틱 MPC에 반영, 해제 시 이전 값 복원
* [260929] InnerRadius 덮어쓰기 값이 있으면 CloseRangeAlwaysVisibleRadius 대신 MPC에 반영
* @date 2026-09-29
*/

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

void UMetropiaVisionVignetteComponent::SetInnerRadiusOverride(float InInnerRadius)
{
	InnerRadiusOverride = FMath::Max(0.f, InInnerRadius);
}

void UMetropiaVisionVignetteComponent::ClearInnerRadiusOverride()
{
	InnerRadiusOverride.Reset();
}

float UMetropiaVisionVignetteComponent::GetRadius() const
{
	if (!ShouldUpdateVisionMPC(VisionMPC))
	{
		return 0.f;
	}

	return UKismetMaterialLibrary::GetScalarParameterValue(GetWorld(), VisionMPC, RadiusParamName);
}

void UMetropiaVisionVignetteComponent::SetRadiusOverride(float InRadius)
{
	if (!RadiusOverride.IsSet())
	{
		RadiusBeforeOverride = GetRadius();
	}
	RadiusOverride = FMath::Max(0.f, InRadius);
}

void UMetropiaVisionVignetteComponent::ClearRadiusOverride()
{
	if (!RadiusOverride.IsSet())
	{
		return;
	}

	RadiusOverride.Reset();
	// 평소 틱은 Radius를 쓰지 않으므로 여기서 직접 되돌려야 한다.
	if (ShouldUpdateVisionMPC(VisionMPC))
	{
		UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), VisionMPC, RadiusParamName, RadiusBeforeOverride);
	}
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
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), VisionMPC, CloseRangeAlwaysVisibleRadiusParamName,
		InnerRadiusOverride.Get(CloseRangeAlwaysVisibleRadius));
	if (RadiusOverride.IsSet())
	{
		UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), VisionMPC, RadiusParamName, RadiusOverride.GetValue());
	}

	// 거리 비네트(Radius/Falloff)와 근접 항상보임(InnerRadius)은 PlayerLocation을 중심으로 그대로 두고,
	// 부채꼴 각도 항만 이 ConeApex를 쓴다. MPC_Vision에 ConeApex가 아직 없으면 조용히 건너뛴다.
	if (HasVectorParameter(VisionMPC, ConeApexParamName))
	{
		UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), VisionMPC, ConeApexParamName, FLinearColor(GetConeApexLocation()));
	}
}
