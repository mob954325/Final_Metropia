/**
 * [261006] 단순 트리거로 사용할 수 있게 수정
 *          스폰할 몬스터의 개수가 0이면 자동 활성화 
 */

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
enum class EMetropiaSpawnClassSelection : uint8 { Single, Random, All };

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

	// 현재 추적 중인 적을 제거하고 스포너를 영구 중지한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Spawner")
	void KillAll();
	
	// Kept for existing callers such as MetropiaTrainArea.
	UFUNCTION(BlueprintCallable, Category="Spawner")
	void SpawnEnemy();

	UFUNCTION(BlueprintCallable, Category="Spawner")
	void ActivateSpawner(AMetropiaCharacter* InTargetPlayer = nullptr);

	UFUNCTION(BlueprintPure, Category="Spawner")
	EMetropiaSpawnerState GetSpawnerState() const { return State; }

	UFUNCTION(BlueprintPure, Category="Spawner")
	int32 GetSpawnedCount() const { return SpawnedCount; }

	UFUNCTION(BlueprintPure, Category="Spawner")
	int32 GetAliveCount() const { return AliveCount; }

	// 호출 버튼에서 연결된 웨이브와 실제 전멸 여부를 조회한다.
	UFUNCTION(BlueprintPure, Category="Spawner")
	AMetropiaEnemySpawnerActor* GetNextSpawner() const { return NextSpawner; }

	UFUNCTION(BlueprintPure, Category="Spawner")
	bool AreAllPlannedEnemiesDead() const;

	// Legacy event: fires only when all planned enemies have spawned and died.
	UPROPERTY(BlueprintAssignable, Category="Spawner|Events")
	FOnAllSpawnedEnemyDead OnAllSpawnedEnemyDead;

	UPROPERTY(BlueprintAssignable, Category="Spawner|Events")
	FOnSpawnerBurstScheduled OnBurstScheduled;

	UPROPERTY(BlueprintAssignable, Category="Spawner|Events")
	FOnSpawnerEnemySpawned OnEnemySpawned;

	UPROPERTY(BlueprintAssignable, Category="Spawner|Events")
	FOnSpawnerEvent OnWaveCleared;

	UPROPERTY(BlueprintAssignable, Category="Spawner|Events")
	FOnSpawnerEvent OnEncounterCleared;

	UPROPERTY(BlueprintAssignable, Category="Spawner|Events")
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

	// 풀로 돌아간 적은 OnDestroyed가 오지 않는다. Die 없이 제거되는 적(호박 자폭)도 집계가 줄도록 같은 처리를 한다. ( 261022 )
	void OnEnemyReleased(AMetropiaEnemyCharacterBase* Enemy);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawner|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawner|Components")
	TObjectPtr<UBoxComponent> SpawnVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spawner|Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Enemies")
	TArray<TSubclassOf<AMetropiaEnemyCharacterBase>> EnemyClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Enemies")
	EMetropiaSpawnClassSelection ClassSelection = EMetropiaSpawnClassSelection::Single;

	// EnemyClasses의 같은 인덱스에 적용할 소환 개수이며, 0이면 해당 항목을 소환하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Enemies", meta=(EditCondition="ClassSelection == EMetropiaSpawnClassSelection::All", ClampMin="0"))
	TArray<int32> EnemySpawnCounts;

	// 개별 소환 개수를 지정하지 않은 인덱스에 적용할 기본 개수이다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Enemies", meta=(EditCondition="ClassSelection == EMetropiaSpawnClassSelection::All", ClampMin="1"))
	int32 SpawnCountPerClass = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Enemies", meta=(EditCondition="ClassSelection == EMetropiaSpawnClassSelection::Single", ClampMin="0"))
	int32 SingleClassIndex = 0;

	// Old BP_EnemySpawner instances keep their assigned class until EnemyClasses is populated.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Legacy", meta=(AdvancedDisplay))
	TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Location")
	TArray<TObjectPtr<ATargetPoint>> SpawnPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Location")
	EMetropiaSpawnArea SpawnArea = EMetropiaSpawnArea::Points;

	// Zero preserves the old behavior of spawning once per assigned point.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Pacing", meta=(EditCondition="ClassSelection != EMetropiaSpawnClassSelection::All", ClampMin="0"))
	int32 TotalSpawnCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Pacing", meta=(ClampMin="1"))
	int32 SpawnPerBurst = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Pacing", meta=(ClampMin="0.0"))
	float SpawnInterval = 1.f;

	// Zero means unlimited.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Pacing", meta=(ClampMin="0"))
	int32 MaxAliveCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Pacing", meta=(ClampMin="0.0"))
	float FirstBurstDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Flow")
	EMetropiaSpawnerTrigger Trigger = EMetropiaSpawnerTrigger::Event;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Flow", meta=(ClampMin="0"))
	int32 ClearThreshold = 0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Spawner|Flow")
	TObjectPtr<AMetropiaEnemySpawnerActor> NextSpawner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Flow", meta=(ClampMin="0.0"))
	float NextWaveDelay = 0.f;

	// Optional for event activation; overlap activation supplies its player automatically.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Spawner|Flow")
	TObjectPtr<AMetropiaCharacter> TargetPlayer;

	// 다음 적 스포너의 트리거로서만 활용할지 설정하는 값 (true = 스폰 안함, false = 적 스폰함 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Flow")
	bool bIsOnlyTrigger = false;
	
private:
	// 자동화 테스트에서 실제 소환 흐름과 내부 집계를 검증한다.
	friend struct FMetropiaEnemySpawnerTestWorld;
	friend class FEnemySpawnerAllClassesTest;
	friend class FEnemySpawnerAllLegacyTest;
	friend class FEnemySpawnerInvalidAllSettingsTest;
	friend class FEnemySpawnerExistingModesTest;
	friend class FEnemySpawnerPerIndexCountsTest;
	friend class FEnemySpawnerMimicImmediateWakeTest;

	void ScheduleBurst(float Delay);
	void SpawnBurst();
	void ActivateNextSpawner();
	void ReconcileEnemies();
	void CheckCompletion();
	void Fail(FName Reason);
	TSubclassOf<AMetropiaEnemyCharacterBase> SelectEnemyClass();
	bool SelectSpawnLocation(FVector& OutLocation);
	int32 GetCapacity() const;

	// 활성화 시 소환 목록을 고정하여 진행 중 등록 목록 변경의 영향을 받지 않는다.
	UPROPERTY(Transient)
	TArray<TSubclassOf<AMetropiaEnemyCharacterBase>> AllEnemyClasses;

	TArray<int32> AllEnemyRemainingCounts;
	int32 NextEnemyClassIndex = 0;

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
	
	UPROPERTY(Transient)
	bool bSpawnerDisabled = false;
};
