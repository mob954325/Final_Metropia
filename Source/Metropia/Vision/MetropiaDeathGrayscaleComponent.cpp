/*
* [260929] 전역 PP 볼륨이 없는 레벨에서는 플레이어 카메라에 PP_Grayscale 연결
* [260929] 사망 연출용 MPC_Grayscale.Intensity 읽기 및 쓰기 구현
* @date 2026-09-29
*/

#include "MetropiaDeathGrayscaleComponent.h"

#include "Camera/CameraComponent.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "UObject/ConstructorHelpers.h"

UMetropiaDeathGrayscaleComponent::UMetropiaDeathGrayscaleComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UMaterialParameterCollection> GrayscaleMPCAsset(
		TEXT("/Game/Visual/MPC_Grayscale.MPC_Grayscale"));
	if (GrayscaleMPCAsset.Succeeded())
	{
		GrayscaleMPC = GrayscaleMPCAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GrayscalePostProcessAsset(
		TEXT("/Game/Visual/PP_Grayscale.PP_Grayscale"));
	if (GrayscalePostProcessAsset.Succeeded())
	{
		GrayscalePostProcess = GrayscalePostProcessAsset.Object;
	}
}

float UMetropiaDeathGrayscaleComponent::GetIntensity() const
{
	if (!IsValid(GrayscaleMPC) || !GetWorld())
	{
		return 0.f;
	}

	return UKismetMaterialLibrary::GetScalarParameterValue(GetWorld(), GrayscaleMPC, IntensityParamName);
}

void UMetropiaDeathGrayscaleComponent::SetIntensity(float InIntensity)
{
	if (!IsValid(GrayscaleMPC) || !GetWorld())
	{
		return;
	}

	EnsurePostProcessMaterial();
	UKismetMaterialLibrary::SetScalarParameterValue(
		GetWorld(), GrayscaleMPC, IntensityParamName, FMath::Clamp(InIntensity, 0.f, 1.f));
}

void UMetropiaDeathGrayscaleComponent::EnsurePostProcessMaterial()
{
	if (bPostProcessMaterialChecked || !IsValid(GrayscalePostProcess))
	{
		return;
	}

	// 이미 전역 볼륨에서 처리하는 레벨이면 카메라에 같은 재질을 중복 등록하지 않는다.
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
	{
		if (!It->bEnabled || !It->bUnbound)
		{
			continue;
		}
		for (const FWeightedBlendable& Blendable : It->Settings.WeightedBlendables.Array)
		{
			if (Blendable.Object.Get() == GrayscalePostProcess.Get() && Blendable.Weight > 0.f)
			{
				bPostProcessMaterialChecked = true;
				return;
			}
		}
	}

	if (AActor* Owner = GetOwner())
	{
		if (UCameraComponent* Camera = Owner->FindComponentByClass<UCameraComponent>())
		{
			Camera->AddOrUpdateBlendable(GrayscalePostProcess, 1.f);
			bPostProcessMaterialChecked = true;
		}
	}
}
