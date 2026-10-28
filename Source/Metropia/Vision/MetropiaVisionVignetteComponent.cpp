/*
* [261026] 시야각 반각 덮어쓰기와 블렌드 추가, MPC에는 유효 시야각을 전달
* @date 2026-10-26
*/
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

float UMetropiaVisionVignetteComponent::ComputeBlendedFieldOfView(float Current, float Target, float DegreesPerSecond, float DeltaTime)
{
	if (DegreesPerSecond <= 0.f)
	{
		return Target;
	}

	return FMath::FInterpConstantTo(Current, Target, DeltaTime, DegreesPerSecond);
}

float UMetropiaVisionVignetteComponent::GetEffectiveFieldOfViewHalfAngleDegrees() const
{
	return EffectiveFieldOfViewHalfAngle < 0.f ? FieldOfViewHalfAngleDegrees : EffectiveFieldOfViewHalfAngle;
}

void UMetropiaVisionVignetteComponent::SetFieldOfViewOverride(float InHalfAngleDegrees, float BlendTime)
{
	const float Target = FMath::Clamp(InHalfAngleDegrees, 0.f, 180.f);
	const float Start = GetEffectiveFieldOfViewHalfAngleDegrees();

	FieldOfViewOverride = Target;
	EffectiveFieldOfViewHalfAngle = Start;
	FieldOfViewBlendSpeed = BlendTime > 0.f ? FMath::Abs(Target - Start) / BlendTime : 0.f;
}

void UMetropiaVisionVignetteComponent::ClearFieldOfViewOverride(float BlendTime)
{
	if (!FieldOfViewOverride.IsSet())
	{
		return;
	}

	const float Start = GetEffectiveFieldOfViewHalfAngleDegrees();

	FieldOfViewOverride.Reset();
	EffectiveFieldOfViewHalfAngle = Start;
	FieldOfViewBlendSpeed = BlendTime > 0.f ? FMath::Abs(FieldOfViewHalfAngleDegrees - Start) / BlendTime : 0.f;
}

void UMetropiaVisionVignetteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 유효 시야각은 MPC가 없어도 가시성 게이팅이 읽으므로 MPC 검사보다 먼저 갱신한다.
	const float TargetFieldOfView = FieldOfViewOverride.Get(FieldOfViewHalfAngleDegrees);
	EffectiveFieldOfViewHalfAngle = EffectiveFieldOfViewHalfAngle < 0.f
		? TargetFieldOfView
		: ComputeBlendedFieldOfView(EffectiveFieldOfViewHalfAngle, TargetFieldOfView, FieldOfViewBlendSpeed, DeltaTime);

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
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), VisionMPC, FieldOfViewHalfAngleDegreesParamName, EffectiveFieldOfViewHalfAngle);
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
