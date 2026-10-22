/**
 * @class : 플레이어 투사체를 다시 쓰는 풀 UMetropiaProjectilePoolSubsystem
 * @authors : 이창진
 */

#include "MetropiaProjectilePoolSubsystem.h"

#include "Engine/World.h"
#include "MetropiaProjectile.h"

AMetropiaProjectile* UMetropiaProjectilePoolSubsystem::AcquireDeferred(TSubclassOf<AMetropiaProjectile> ProjectileClass,
	const FTransform& SpawnTransform, AActor* InOwner, APawn* InInstigator)
{
	UWorld* World = GetWorld();
	if (!World || !ProjectileClass)
	{
		return nullptr;
	}

	if (TArray<TWeakObjectPtr<AMetropiaProjectile>>* FreeList = FreeProjectiles.Find(ProjectileClass.Get()))
	{
		while (FreeList->Num() > 0)
		{
			// 레벨 전환이나 BP의 DestroyActor로 이미 사라진 것은 버리고 다음 것을 본다.
			AMetropiaProjectile* Pooled = FreeList->Pop(EAllowShrinking::No).Get();
			if (IsValid(Pooled))
			{
				Pooled->PrepareForReuse(SpawnTransform, InOwner, InInstigator);
				return Pooled;
			}
		}
	}

	AMetropiaProjectile* Spawned = World->SpawnActorDeferred<AMetropiaProjectile>(
		ProjectileClass,
		SpawnTransform,
		InOwner,
		InInstigator,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Spawned)
	{
		Spawned->MarkPooled();
	}
	return Spawned;
}

void UMetropiaProjectilePoolSubsystem::LaunchProjectile(AMetropiaProjectile* Projectile, const FTransform& SpawnTransform)
{
	if (!IsValid(Projectile))
	{
		return;
	}

	// 처음 만든 것은 평소처럼 FinishSpawning이 BeginPlay를 부른다. 재사용은 BeginPlay가 다시 돌지 않으니 직접 발사 준비를 한다.
	if (Projectile->HasActorBegunPlay())
	{
		Projectile->StartFlight(/*bReused=*/true);
	}
	else
	{
		Projectile->FinishSpawning(SpawnTransform);
	}
}

bool UMetropiaProjectilePoolSubsystem::Release(AMetropiaProjectile* Projectile)
{
	if (!IsValid(Projectile))
	{
		return false;
	}

	TArray<TWeakObjectPtr<AMetropiaProjectile>>& FreeList = FreeProjectiles.FindOrAdd(Projectile->GetClass());
	if (FreeList.Num() >= MaxPooledPerClass)
	{
		return false;
	}

	FreeList.Add(Projectile);
	return true;
}

int32 UMetropiaProjectilePoolSubsystem::GetPooledCount(TSubclassOf<AMetropiaProjectile> ProjectileClass) const
{
	const TArray<TWeakObjectPtr<AMetropiaProjectile>>* FreeList = FreeProjectiles.Find(ProjectileClass.Get());
	return FreeList ? FreeList->Num() : 0;
}
