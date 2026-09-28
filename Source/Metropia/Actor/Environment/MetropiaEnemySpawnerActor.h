#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaEnemySpawnerActor.generated.h"

class ATargetPoint;
class AMetropiaCharacter;
class AMetropiaEnemyCharacterBase;
class UBoxComponent;
class USceneComponent;
class UPrimitiveComponent;

UENUM(BlueprintType)
enum class EMetropiaSpawnClassSelection : uint8 { Single, Random };

UENUM(BlueprintType)
enum class EMetropiaSpawnerTrigger : uint8 { Event, PlayerOverlap, PreviousWave };

UENUM(BlueprintType)
enum class EMetropiaSpawnArea : uint8 { Points, Volume };

UENUM(BlueprintType)
enum class EMetropiaSpawnerState : uint8 { Inactive, Active, Cleared, Failed };

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAllSpawnedEnemyDead);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSpawnerEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpawnerEnemySpawned, AMetropiaEnemyCharacterBase*, Enemy);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpawnerFailed, FName, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnSpawnerBurstScheduled, FVector, Location, float, Delay, int32, Count);

/** Server-owned encounter wave. Visuals are supplied by delegate listeners. */
/**
 * @brief 적 스포너
 * @author 이성호
 * @details 적 스폰 개수, 스폰량 조절, 스폰 뒤치등을 설정할 수 있는 엑터 
 */
UCLASS()
class METROPIA_API AMetropiaEnemySpawnerActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaEnemySpawnerActor();

	// Kept for existing callers such as MetropiaTrainArea.
	UFUNCTION(BlueprintCallable, Category="Spawn")
	void SpawnEnemy();

	UFUNCTION(BlueprintCallable, Category="Spawn")
	void ActivateSpawner(AMetropiaCharacter* InTargetPlayer = nullptr);

	UFUNCTION(BlueprintPure, Category="Spawn")
	EMetropiaSpawnerState GetSpawnerState() const { return State; }

	UFUNCTION(BlueprintPure, Category="Spawn")
	int32 GetSpawnedCount() const { return SpawnedCount; }

	UFUNCTION(BlueprintPure, Category="Spawn")
	int32 GetAliveCount() const { return AliveCount; }

	// Legacy event: fires only when all planned enemies have spawned and died.
	UPROPERTY(BlueprintAssignable, Category="Spawn|Events")
	FOnAllSpawnedEnemyDead OnAllSpawnedEnemyDead;

	UPROPERTY(BlueprintAssignable, Category="Spawn|Events")
	FOnSpawnerBurstScheduled OnBurstScheduled;

	UPROPERTY(BlueprintAssignable, Category="Spawn|Events")
	FOnSpawnerEnemySpawned OnEnemySpawned;

	UPROPERTY(BlueprintAssignable, Category="Spawn|Events")
	FOnSpawnerEvent OnWaveCleared;

	UPROPERTY(BlueprintAssignable, Category="Spawn|Events")
	FOnSpawnerEvent OnEncounterCleared;

	UPROPERTY(BlueprintAssignable, Category="Spawn|Events")
	FOnSpawnerFailed OnSpawnFailed;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnEnemyDead();

	UFUNCTION()
	void OnEnemyDestroyed(AActor* DestroyedActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawn|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawn|Components")
	TObjectPtr<UBoxComponent> SpawnVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawn|Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Enemies")
	TArray<TSubclassOf<AMetropiaEnemyCharacterBase>> EnemyClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Enemies")
	EMetropiaSpawnClassSelection ClassSelection = EMetropiaSpawnClassSelection::Single;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Enemies", meta=(EditCondition="ClassSelection == EMetropiaSpawnClassSelection::Single", ClampMin="0"))
	int32 SingleClassIndex = 0;

	// Old BP_EnemySpawner instances keep their assigned class until EnemyClasses is populated.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Legacy", meta=(AdvancedDisplay))
	TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Location")
	TArray<TObjectPtr<ATargetPoint>> SpawnPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Location")
	EMetropiaSpawnArea SpawnArea = EMetropiaSpawnArea::Points;

	// Zero preserves the old behavior of spawning once per assigned point.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Pacing", meta=(ClampMin="0"))
	int32 TotalSpawnCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Pacing", meta=(ClampMin="1"))
	int32 SpawnPerBurst = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Pacing", meta=(ClampMin="0.0"))
	float SpawnInterval = 1.f;

	// Zero means unlimited.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Pacing", meta=(ClampMin="0"))
	int32 MaxAliveCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Pacing", meta=(ClampMin="0.0"))
	float FirstBurstDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Flow")
	EMetropiaSpawnerTrigger Trigger = EMetropiaSpawnerTrigger::Event;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Flow", meta=(ClampMin="0"))
	int32 ClearThreshold = 0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Spawn|Flow")
	TObjectPtr<AMetropiaEnemySpawnerActor> NextSpawner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn|Flow", meta=(ClampMin="0.0"))
	float NextWaveDelay = 0.f;

	// Optional for event activation; overlap activation supplies its player automatically.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Spawn|Flow")
	TObjectPtr<AMetropiaCharacter> TargetPlayer;

private:
	void ScheduleBurst(float Delay);
	void SpawnBurst();
	void ActivateNextSpawner();
	void ReconcileEnemies();
	void CheckCompletion();
	void Fail(FName Reason);
	TSubclassOf<AMetropiaEnemyCharacterBase> SelectEnemyClass() const;
	bool SelectSpawnLocation(FVector& OutLocation);
	int32 GetCapacity() const;

	EMetropiaSpawnerState State = EMetropiaSpawnerState::Inactive;
	int32 SpawnedCount = 0;
	int32 AliveCount = 0;
	int32 PlannedCount = 0;
	int32 ScheduledCount = 0;
	int32 NextPointIndex = 0;
	int32 FailedBurstCount = 0;
	bool bAllDeadBroadcast = false;
	bool bBurstInProgress = false;
	FTimerHandle BurstTimer;
	FTimerHandle NextWaveTimer;
	TSet<TWeakObjectPtr<AMetropiaEnemyCharacterBase>> LiveEnemies;
};
