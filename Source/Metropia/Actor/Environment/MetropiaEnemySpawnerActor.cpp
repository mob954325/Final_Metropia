#include "MetropiaEnemySpawnerActor.h"

#include "Engine/TargetPoint.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"

AMetropiaEnemySpawnerActor::AMetropiaEnemySpawnerActor()
{
	PrimaryActorTick.bCanEverTick = false;

}

void AMetropiaEnemySpawnerActor::SpawnEnemy()
{
	if (!EnemyClass ||  SpawnPoints.IsEmpty())
	{
		// enemyclass나 spawnpoint를 지정하세요
		return;
	}
	
	UWorld* World = GetWorld();
	for (int i = 0; i < SpawnPoints.Num(); i++)
	{
		FVector SpawnLocation = SpawnPoints[i]->GetActorLocation();
		AMetropiaEnemyCharacterBase* SpawnedEnemy = World->SpawnActor<AMetropiaEnemyCharacterBase>(EnemyClass, SpawnLocation, FRotator::ZeroRotator);
		if (SpawnedEnemy)
		{
			SpawnedEnemy->OnDead.AddUniqueDynamic(this, &AMetropiaEnemySpawnerActor::OnEnemyDestroy);
		}
	}
	
	RemainCount = SpawnPoints.Num();
}

void AMetropiaEnemySpawnerActor::OnEnemyDestroy()
{
	RemainCount--;
	
	if (RemainCount <= 0)
	{
		OnAllSpawnedEnemyDead.Broadcast();
	}
}
