#include "MetropiaAnimNotify_SpawnDecalActor.h"

#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

bool UMetropiaAnimNotify_SpawnDecalActor::CanSpawnDecal(const UObject* WorldContextObject) const
{
	const UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;

	// 데디케이트 서버는 화면이 없다. 데칼은 순수 연출이라 스폰할 필요가 없다.
	return IsValid(World) && World->GetNetMode() != NM_DedicatedServer;
}

FVector UMetropiaAnimNotify_SpawnDecalActor::ResolveGroundLocation(const UObject* WorldContextObject, const FVector& InLocation) const
{
	if (!bProjectToGround)
	{
		return InLocation;
	}

	UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return InLocation;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaSkillDecalGroundTrace), true);

	FHitResult Hit;
	const FVector Start = InLocation + FVector(0.f, 0.f, GroundTraceDistance);
	const FVector End = InLocation - FVector(0.f, 0.f, GroundTraceDistance);

	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams))
	{
		return Hit.ImpactPoint;
	}

	return InLocation;
}

void UMetropiaAnimNotify_SpawnDecalActor::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!IsValid(MeshComp) || !DecalActorClass || !CanSpawnDecal(MeshComp))
	{
		return;
	}

	UWorld* World = MeshComp->GetWorld();
	if (!World)
	{
		return;
	}

	FTransform SocketTransform = MeshComp->GetComponentTransform();
	if (!SocketName.IsNone())
	{
		if (MeshComp->DoesSocketExist(SocketName))
		{
			SocketTransform = MeshComp->GetSocketTransform(SocketName);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("UMetropiaAnimNotify_SpawnDecalActor::Notify socket '%s' does not exist on %s."),
				*SocketName.ToString(), *MeshComp->GetName());
		}
	}

	const FVector SpawnLocation = ResolveGroundLocation(MeshComp, SocketTransform.TransformPosition(LocationOffset));
	const FRotator SpawnRotation = (SocketTransform.GetRotation() * FQuat(RotationOffset)).Rotator();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = MeshComp->GetOwner();
	// 데칼은 캐릭터/월드 콜리전에 밀려나면 안 된다. 항상 지정한 자리에 그대로 찍는다.
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AActor* DecalActor = World->SpawnActor<AActor>(DecalActorClass, SpawnLocation, SpawnRotation, SpawnParams);
	if (DecalActor)
	{
		DecalActor->SetActorScale3D(Scale);
	}
}
