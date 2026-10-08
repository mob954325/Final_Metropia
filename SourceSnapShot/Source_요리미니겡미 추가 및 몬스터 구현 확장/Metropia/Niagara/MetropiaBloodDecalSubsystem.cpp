#include "MetropiaBloodDecalSubsystem.h"

#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "MetropiaBloodDecalSettings.h"

namespace
{
	constexpr float GroundTraceDistance = 500.f;
}

void UMetropiaBloodDecalSubsystem::RequestGroundDecal(const UObject* WorldContextObject, FVector ImpactLocation)
{
	UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	const UMetropiaBloodDecalSettings* Settings = GetDefault<UMetropiaBloodDecalSettings>();
	UMaterialInterface* DecalMaterial = IsValid(Settings) ? Settings->DecalMaterial.LoadSynchronous() : nullptr;
	if (!IsValid(DecalMaterial))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBloodDecalSubsystem::RequestGroundDecal missing DecalMaterial in UMetropiaBloodDecalSettings"));
		return;
	}

	FHitResult GroundHit;
	const bool bHitGround = World->LineTraceSingleByChannel(
		GroundHit,
		ImpactLocation,
		ImpactLocation - FVector(0.f, 0.f, GroundTraceDistance),
		ECC_Visibility);
	if (!bHitGround)
	{
		return;
	}

	UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(
		World,
		DecalMaterial,
		Settings->DecalSize,
		GroundHit.ImpactPoint,
		FRotationMatrix::MakeFromZ(-GroundHit.ImpactNormal).Rotator());
	if (!IsValid(Decal))
	{
		return;
	}

	Decal->SetFadeOut(Settings->FadeStartDelay, Settings->FadeOutDuration, true);

	const int32 EvictionCount = ComputeEvictionCount(ActiveDecals.Num() + 1, Settings->MaxConcurrentDecals);
	for (int32 Index = 0; Index < EvictionCount && ActiveDecals.Num() > 0; ++Index)
	{
		if (UDecalComponent* OldestDecal = ActiveDecals[0].Get())
		{
			if (AActor* OldestOwner = OldestDecal->GetOwner())
			{
				OldestOwner->Destroy();
			}
		}
		ActiveDecals.RemoveAt(0);
	}

	ActiveDecals.Add(Decal);
}

int32 UMetropiaBloodDecalSubsystem::ComputeEvictionCount(int32 CurrentCount, int32 MaxConcurrentDecals)
{
	if (MaxConcurrentDecals <= 0)
	{
		return CurrentCount;
	}
	return FMath::Clamp(CurrentCount - MaxConcurrentDecals + 1, 0, CurrentCount);
}
