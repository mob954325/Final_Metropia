/**
 * @class : 스포너가 소환하는 적을 다시 쓰는 풀 UMetropiaEnemyPoolSubsystem
 */

#include "MetropiaEnemyPoolSubsystem.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "MetropiaEnemyCharacterBase.h"

namespace MetropiaEnemyPool
{
	static TAutoConsoleVariable<int32> CVarEnable(
		TEXT("Metropia.EnemyPool.Enable"), 1,
		TEXT("1이면 스포너가 적을 풀에서 재사용한다. 0이면 새 소환은 예전처럼 SpawnActor한다(이미 풀에 있는 적은 그대로 반환된다)."));

	static TAutoConsoleVariable<int32> CVarMaxPerClass(
		TEXT("Metropia.EnemyPool.MaxPerClass"), 16,
		TEXT("클래스마다 쉬게 둘 수 있는 최대 적 수. 넘치면 파괴한다."));
}

bool UMetropiaEnemyPoolSubsystem::IsPoolingEnabled()
{
	return MetropiaEnemyPool::CVarEnable.GetValueOnGameThread() != 0;
}

void UMetropiaEnemyPoolSubsystem::Deinitialize()
{
	FreeEnemies.Empty();
	Super::Deinitialize();
}

AMetropiaEnemyCharacterBase* UMetropiaEnemyPoolSubsystem::Acquire(
	TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass, const FVector& Location, const FRotator& Rotation)
{
	UWorld* World = GetWorld();
	if (!World || !EnemyClass)
	{
		return nullptr;
	}

	const AMetropiaEnemyCharacterBase* ClassDefault = EnemyClass->GetDefaultObject<AMetropiaEnemyCharacterBase>();
	const bool bUsePool = IsPoolingEnabled() && ClassDefault && ClassDefault->CanBePooled();

	if (bUsePool)
	{
		if (TArray<TWeakObjectPtr<AMetropiaEnemyCharacterBase>>* FreeList = FreeEnemies.Find(EnemyClass.Get()))
		{
			while (FreeList->Num() > 0)
			{
				// 레벨 전환이나 BP의 DestroyActor로 이미 사라진 것은 버리고 다음 것을 본다.
				AMetropiaEnemyCharacterBase* Pooled = FreeList->Pop(EAllowShrinking::No).Get();
				if (!IsValid(Pooled) || !Pooled->IsPooledIdle())
				{
					continue;
				}

				if (Pooled->ResetForReuse(FTransform(Rotation, Location)))
				{
					return Pooled;
				}

				// 자리가 막혔다. 적은 스스로 쉬는 상태로 돌아갔으니 다시 보관하고 이번 소환은 실패로 둔다.
				FreeList->Add(Pooled);
				return nullptr;
			}
		}
	}

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

	AMetropiaEnemyCharacterBase* Spawned = World->SpawnActor<AMetropiaEnemyCharacterBase>(EnemyClass, Location, Rotation, Parameters);
	if (IsValid(Spawned) && bUsePool)
	{
		Spawned->MarkPooledInstance();
	}
	return Spawned;
}

bool UMetropiaEnemyPoolSubsystem::Release(AMetropiaEnemyCharacterBase* Enemy)
{
	if (!IsValid(Enemy) || !Enemy->IsPooledInstance())
	{
		return false;
	}

	TArray<TWeakObjectPtr<AMetropiaEnemyCharacterBase>>& FreeList = FreeEnemies.FindOrAdd(Enemy->GetClass());
	if (FreeList.Contains(Enemy))
	{
		return true;
	}

	if (FreeList.Num() >= FMath::Max(0, MetropiaEnemyPool::CVarMaxPerClass.GetValueOnGameThread()))
	{
		return false;
	}

	// 쉬는 상태로 만든 뒤 보관한다. 스포너 집계 알림(OnReleasedToPool)도 여기서 나간다.
	Enemy->EnterPool();
	FreeList.Add(Enemy);
	return true;
}

void UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(AMetropiaEnemyCharacterBase* Enemy)
{
	if (!IsValid(Enemy))
	{
		return;
	}

	if (Enemy->IsPooledInstance() && Enemy->HasAuthority())
	{
		if (UWorld* World = Enemy->GetWorld())
		{
			if (UMetropiaEnemyPoolSubsystem* Pool = World->GetSubsystem<UMetropiaEnemyPoolSubsystem>())
			{
				if (Pool->Release(Enemy))
				{
					return;
				}
			}
		}
	}

	Enemy->Destroy();
}

int32 UMetropiaEnemyPoolSubsystem::GetPooledCount(TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass) const
{
	const TArray<TWeakObjectPtr<AMetropiaEnemyCharacterBase>>* FreeList = FreeEnemies.Find(EnemyClass.Get());
	return FreeList ? FreeList->Num() : 0;
}
