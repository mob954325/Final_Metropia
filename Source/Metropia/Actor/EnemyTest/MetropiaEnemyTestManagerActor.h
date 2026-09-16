#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaEnemyTestTypes.h"
#include "MetropiaEnemyTestManagerActor.generated.h"

class AMetropiaEnemyCharacterBase;
class ATargetPoint;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMetropiaEnemyTestStateChanged);

/** Owns only enemies created through the enemy test panel. Intended for standalone testing. */
UCLASS()
class METROPIA_API AMetropiaEnemyTestManagerActor : public AActor
{
	GENERATED_BODY()
	
public:
	AMetropiaEnemyTestManagerActor();

	UFUNCTION(BlueprintCallable, Category = "Enemy Test")
	AMetropiaEnemyCharacterBase* SpawnEnemy(EMetropiaEnemyTestType EnemyType);

	UFUNCTION(BlueprintCallable, Category = "Enemy Test")
	AMetropiaEnemyCharacterBase* RespawnDummy();

	UFUNCTION(BlueprintCallable, Category = "Enemy Test")
	void SetDummyInvincible(bool bInvincible);

	// Includes this manager's dummy; never removes enemies placed in the level.
	UFUNCTION(BlueprintCallable, Category = "Enemy Test")
	void RemoveAllEnemies();

	// Counts existing spawned actors, including corpses until they are destroyed.
	UFUNCTION(BlueprintPure, Category = "Enemy Test")
	int32 GetSpawnedEnemyCount() const;

	UFUNCTION(BlueprintPure, Category = "Enemy Test")
	bool IsDummyInvincible() const { return bDummyInvincible; }

	UPROPERTY(BlueprintAssignable, Category = "Enemy Test")
	FMetropiaEnemyTestStateChanged OnTestStateChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Test|Classes")
	TMap<EMetropiaEnemyTestType, TSubclassOf<AMetropiaEnemyCharacterBase>> EnemyClasses;

	// Assign BP_DummyEnemy in the manager Blueprint or placed instance.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Test|Classes")
	TSubclassOf<AMetropiaEnemyCharacterBase> DummyEnemyClass;

	// TargetPoint locations represent the character's capsule center.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Enemy Test|Spawn Points")
	TObjectPtr<ATargetPoint> EnemySpawnPoint;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Enemy Test|Spawn Points")
	TObjectPtr<ATargetPoint> DummySpawnPoint;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	AMetropiaEnemyCharacterBase* SpawnAtPoint(TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass, ATargetPoint* SpawnPoint);
	void RegisterEnemy(AMetropiaEnemyCharacterBase* Enemy);

	UFUNCTION()
	void HandleEnemyDestroyed(AActor* DestroyedActor);

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AMetropiaEnemyCharacterBase>> SpawnedEnemies;

	UPROPERTY(Transient)
	TWeakObjectPtr<AMetropiaEnemyCharacterBase> DummyEnemy;

	UPROPERTY(EditAnywhere, Category = "Enemy Test")
	bool bDummyInvincible = true;
};
