#include "MetropiaRollFxComponent.h"

#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

UMetropiaRollFxComponent::UMetropiaRollFxComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// 구르는 동안에만 돌면 된다. 평소에는 꺼 둔다.
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

float UMetropiaRollFxComponent::ComputeAfterimageOpacity(float Elapsed, float Lifetime, float StartOpacity)
{
	if (Lifetime <= 0.f)
	{
		return 0.f;
	}

	const float Remaining = 1.f - FMath::Clamp(Elapsed / Lifetime, 0.f, 1.f);
	// 제곱으로 빼면 뒤쪽이 빨리 사라져서 잔상이 지저분하게 남지 않는다.
	return FMath::Clamp(StartOpacity, 0.f, 1.f) * Remaining * Remaining;
}

USkeletalMeshComponent* UMetropiaRollFxComponent::GetOwnerMesh() const
{
	const AActor* Owner = GetOwner();
	return IsValid(Owner) ? Owner->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
}

FVector UMetropiaRollFxComponent::ComputeGroundLocation(const USkeletalMeshComponent* Mesh, FName SocketName) const
{
	if (!IsValid(Mesh))
	{
		const AActor* Owner = GetOwner();
		return IsValid(Owner) ? Owner->GetActorLocation() : FVector::ZeroVector;
	}

	const FVector Start = SocketName.IsNone() || !Mesh->DoesSocketExist(SocketName)
		? Mesh->GetComponentLocation()
		: Mesh->GetSocketLocation(SocketName);

	const UWorld* World = GetWorld();
	if (!World || GroundTraceDistance <= 0.f)
	{
		return Start;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(MetropiaRollFxGround), /*bTraceComplex=*/false);
	Params.AddIgnoredActor(GetOwner());

	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Start, Start - FVector(0.f, 0.f, GroundTraceDistance),
		ECC_Visibility, Params))
	{
		return Hit.ImpactPoint;
	}

	return Start;
}

void UMetropiaRollFxComponent::PlayGroundKick(FName FootSocketName)
{
	if (!bEnableRollFx || !bEnableGroundKick)
	{
		return;
	}

	const AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	const FVector GroundLocation = ComputeGroundLocation(GetOwnerMesh(), FootSocketName);
	// 구르는 방향으로 눕혀서 뿌려야 "차고 나가는" 방향이 읽힌다.
	const FRotator KickRotation = Owner->GetActorForwardVector().Rotation();

	if (GroundKickDustTag.IsValid())
	{
		UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(
			this, GroundKickDustTag, GroundLocation, KickRotation, GroundKickScale);
	}

	if (GroundKickDebrisTag.IsValid())
	{
		UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(
			this, GroundKickDebrisTag, GroundLocation, KickRotation, GroundKickScale);
	}
}

void UMetropiaRollFxComponent::PlayLandingDust()
{
	if (!bEnableRollFx || !bEnableLandingDust)
	{
		return;
	}

	if (!LandingDustTag.IsValid())
	{
		return;
	}

	const AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(
		this, LandingDustTag, ComputeGroundLocation(GetOwnerMesh(), NAME_None),
		Owner->GetActorForwardVector().Rotation(), GroundKickScale);
}

void UMetropiaRollFxComponent::StartRollTrail()
{
	if (bTrailActive)
	{
		return;
	}

	// 트레일도 잔상도 꺼져 있으면 틱을 켤 이유가 없다.
	if (!bEnableRollFx || (!bEnableBodyTrail && !bEnableAfterimage))
	{
		return;
	}

	bTrailActive = true;
	// 첫 장을 바로 남겨야 구르기 시작이 허전하지 않다.
	TimeUntilNextAfterimage = 0.f;
	SetComponentTickEnabled(true);

	if (!bEnableBodyTrail || !BodyTrailTag.IsValid())
	{
		return;
	}

	USkeletalMeshComponent* Mesh = GetOwnerMesh();
	if (!IsValid(Mesh))
	{
		return;
	}

	const FName AttachPoint = Mesh->DoesSocketExist(BodyTrailSocketName) ? BodyTrailSocketName : NAME_None;
	TrailComponent = UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAttached(
		this, BodyTrailTag, Mesh, AttachPoint,
		FVector::ZeroVector, FRotator::ZeroRotator, BodyTrailScale,
		EAttachLocation::KeepRelativeOffset, /*bAllowPooling=*/false); // 구르는 동안 들고 있다가 Deactivate한다.
}

void UMetropiaRollFxComponent::StopRollTrail()
{
	bTrailActive = false;

	if (IsValid(TrailComponent))
	{
		// Destroy가 아니라 Deactivate다. 이미 나간 리본은 수명이 다할 때까지 두고
		// 새로 내보내는 것만 멈춰야 꼬리가 뚝 끊기지 않는다.
		TrailComponent->Deactivate();
		TrailComponent = nullptr;
	}

	// 남은 잔상이 사라질 때까지는 계속 돌아야 하므로 여기서 틱을 끄지 않는다.
}

void UMetropiaRollFxComponent::SpawnAfterimage()
{
	if (!bEnableRollFx || !bEnableAfterimage)
	{
		return;
	}

	if (!IsValid(AfterimageMaterial) || MaxAfterimages <= 0)
	{
		return;
	}

	AActor* Owner = GetOwner();
	USkeletalMeshComponent* Mesh = GetOwnerMesh();
	if (!IsValid(Owner) || !IsValid(Mesh) || !IsValid(Mesh->GetSkinnedAsset()))
	{
		return;
	}

	// 가장 오래된 것부터 거둬서 장수를 지킨다. 지우지 않고 쉬는 목록으로 보내 바로 다시 쓴다. ( 261020 )
	while (Afterimages.Num() >= MaxAfterimages)
	{
		FAfterimage Oldest = MoveTemp(Afterimages[0]);
		Afterimages.RemoveAt(0);
		ReleaseAfterimage(MoveTemp(Oldest));
	}

	FAfterimage Entry;
	if (!AcquireAfterimage(Owner, Mesh, Entry))
	{
		return;
	}

	UPoseableMeshComponent* Poseable = Entry.Mesh.Get();
	// 캐릭터에 붙이지 않는다. 붙이면 캐릭터를 따라가서 잔상이 되지 않는다.
	Poseable->SetWorldTransform(Mesh->GetComponentTransform());
	Poseable->CopyPoseFromSkeletalComponent(Mesh);
	Poseable->SetVisibility(true);

	for (const TWeakObjectPtr<UMaterialInstanceDynamic>& WeakMaterial : Entry.Materials)
	{
		if (UMaterialInstanceDynamic* Dynamic = WeakMaterial.Get())
		{
			Dynamic->SetScalarParameterValue(AfterimageOpacityParamName, AfterimageStartOpacity);
		}
	}

	Entry.Elapsed = 0.f;
	Afterimages.Add(MoveTemp(Entry));
	SetComponentTickEnabled(true);
}

bool UMetropiaRollFxComponent::AcquireAfterimage(AActor* Owner, USkeletalMeshComponent* Mesh, FAfterimage& OutAfterimage)
{
	USkinnedAsset* CurrentAsset = Mesh->GetSkinnedAsset();

	while (FreeAfterimages.Num() > 0)
	{
		FAfterimage Candidate = FreeAfterimages.Pop(EAllowShrinking::No);
		UPoseableMeshComponent* Poseable = Candidate.Mesh.Get();
		if (IsValid(Poseable) && Candidate.Asset.Get() == CurrentAsset)
		{
			OutAfterimage = MoveTemp(Candidate);
			return true;
		}

		// 캐릭터 메시가 바뀌었거나 이미 사라졌다. 이 잔상은 버린다.
		if (IsValid(Poseable))
		{
			Poseable->DestroyComponent();
		}
	}

	UPoseableMeshComponent* Poseable = NewObject<UPoseableMeshComponent>(Owner);
	if (!Poseable)
	{
		return false;
	}

	Poseable->SetSkinnedAssetAndUpdate(CurrentAsset, /*bReinitPose=*/true);
	Poseable->RegisterComponent();
	Poseable->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Poseable->SetCastShadow(false);
	Poseable->bReceivesDecals = false;

	OutAfterimage = FAfterimage();
	OutAfterimage.Mesh = Poseable;
	OutAfterimage.Asset = CurrentAsset;

	const int32 NumMaterials = Poseable->GetNumMaterials();
	for (int32 Index = 0; Index < NumMaterials; ++Index)
	{
		if (UMaterialInstanceDynamic* Dynamic = Poseable->CreateDynamicMaterialInstance(Index, AfterimageMaterial))
		{
			OutAfterimage.Materials.Add(Dynamic);
		}
	}
	return true;
}

void UMetropiaRollFxComponent::ReleaseAfterimage(FAfterimage&& Afterimage)
{
	UPoseableMeshComponent* Poseable = Afterimage.Mesh.Get();
	if (!IsValid(Poseable))
	{
		return;
	}

	// 숨기면 그리지 않는다. 다음 잔상에서 위치와 자세만 다시 잡아 쓴다.
	Poseable->SetVisibility(false);
	FreeAfterimages.Add(MoveTemp(Afterimage));
}

void UMetropiaRollFxComponent::UpdateAfterimages(float DeltaTime)
{
	for (int32 Index = Afterimages.Num() - 1; Index >= 0; --Index)
	{
		FAfterimage& Entry = Afterimages[Index];
		Entry.Elapsed += DeltaTime;

		UPoseableMeshComponent* Mesh = Entry.Mesh.Get();
		if (!IsValid(Mesh) || Entry.Elapsed >= AfterimageLifetime)
		{
			FAfterimage Finished = MoveTemp(Entry);
			Afterimages.RemoveAt(Index);
			ReleaseAfterimage(MoveTemp(Finished));
			continue;
		}

		const float Opacity = ComputeAfterimageOpacity(Entry.Elapsed, AfterimageLifetime, AfterimageStartOpacity);
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& WeakMaterial : Entry.Materials)
		{
			if (UMaterialInstanceDynamic* Dynamic = WeakMaterial.Get())
			{
				Dynamic->SetScalarParameterValue(AfterimageOpacityParamName, Opacity);
			}
		}
	}
}

void UMetropiaRollFxComponent::ClearAfterimages()
{
	for (TArray<FAfterimage>* List : { &Afterimages, &FreeAfterimages })
	{
		for (FAfterimage& Entry : *List)
		{
			if (UPoseableMeshComponent* Mesh = Entry.Mesh.Get())
			{
				Mesh->DestroyComponent();
			}
		}
		List->Reset();
	}
}

void UMetropiaRollFxComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                             FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bTrailActive && bEnableAfterimage)
	{
		TimeUntilNextAfterimage -= DeltaTime;
		if (TimeUntilNextAfterimage <= 0.f)
		{
			TimeUntilNextAfterimage = AfterimageInterval;
			SpawnAfterimage();
		}
	}

	UpdateAfterimages(DeltaTime);

	// 트레일도 끝났고 남은 잔상도 없으면 더 돌 이유가 없다.
	if (!bTrailActive && Afterimages.Num() == 0)
	{
		SetComponentTickEnabled(false);
	}
}

void UMetropiaRollFxComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopRollTrail();
	ClearAfterimages();
	Super::EndPlay(EndPlayReason);
}
