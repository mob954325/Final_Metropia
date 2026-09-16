#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaEnemySpawnerActor.generated.h"


class ATargetPoint;
class AMetropiaEnemyCharacterBase;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAllSpawnedEnemyDead);

/**
 * @brief 특정 위치로 몬스터를 랜덤 스폰 하는 맥터
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaEnemySpawnerActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaEnemySpawnerActor();
	void SpawnEnemy();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Spawn")
	FOnAllSpawnedEnemyDead OnAllSpawnedEnemyDead;
	
protected:
	UFUNCTION()
	void OnEnemyDestroy();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TArray<TObjectPtr<ATargetPoint>> SpawnPoints;
	
	int RemainCount = 0;
};
