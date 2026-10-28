/**
 * [261026] 몬스터가 열차 창문으로 뛰어들어 진입하는 연출 추가
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaTrainWindowEntryComponent.generated.h"

class AMetropiaEnemyCharacterBase;
class AMetropiaEnemySpawnerActor;
class AMetropiaTrainWindow;
class UMetropiaTrainWindowBreakComponent;

/**
 * @brief 몬스터가 창문 바깥에서 곡선으로 도약해 유리를 깨고 열차 안으로 들어오는 연출
 * @details
 *  열차(AMetropiaTrainArea)에 붙고, 같은 액터의 UMetropiaTrainWindowBreakComponent가 관리하는 창문을 사용한다.
 *  스포너의 OnEnemySpawned를 받아서 스폰된 몬스터를 가로챈다. (BindSpawner, Arm 이후에만 동작)
 *
 *  한 마리의 흐름:
 *   1. BeginEntry: 담당 창문 배정, 창문 바깥 시작점으로 이동, AI 정지(PauseLogic), 무적, 도약 전까지 숨김
 *   2. 지연 뒤 시작점 - 창문 중심 - 착지점을 잇는 곡선으로 이동. 몸을 눕혀(다이브 자세) 창문을 통과한다.
 *   3. 몸의 앞쪽 끝이 창문 면을 지나는 순간 그 위치와 이동 방향으로 유리를 깨뜨린다.
 *   4. 착지 후 잠깐 쉬고 충돌, 무적, AI를 복원한다.
 *
 *  애니메이션 없이 기존 이동 애니메이션 상태로 날아간다.
 */
UCLASS(ClassGroup = (TrainWindow), meta = (BlueprintSpawnableComponent))
class METROPIA_API UMetropiaTrainWindowEntryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaTrainWindowEntryComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 스포너의 OnEnemySpawned에 연결한다. (AMetropiaTrainArea::BeginPlay) */
	void BindSpawner(AMetropiaEnemySpawnerActor* Spawner);

	/** 열차가 도착해 몬스터가 쏟아지기 시작할 때 호출한다. 이후 스폰되는 몬스터를 창문으로 진입시킨다. */
	UFUNCTION(BlueprintCallable, Category = "TrainWindow|Entry")
	void Arm();

	/** false면 진입 연출을 쓰지 않고 기존처럼 스폰 즉시 창문을 일괄로 깬다. */
	UFUNCTION(BlueprintPure, Category = "TrainWindow|Entry")
	bool IsEntryEnabled() const { return bUseWindowEntry; }

	/**
	 * 몬스터를 창문으로 진입시킨다.
	 * @param SpawnLocation 몬스터가 스폰된 위치. 담당 창문을 고를 때 쓴다.
	 */
	bool BeginEntry(AMetropiaEnemyCharacterBase* Enemy, const FVector& SpawnLocation);

	/** 진행 중인 모든 진입을 멈추고 몬스터의 상태를 복원한다. */
	void CancelAll();

	UFUNCTION(BlueprintPure, Category = "TrainWindow|Entry")
	int32 GetActiveEntryCount() const { return Entries.Num(); }

	/** false면 진입 연출을 쓰지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry")
	bool bUseWindowEntry = true;

	/** 곡선 이동 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry", meta = (ClampMin = "0.1", Units = "s"))
	float EntryDuration = 0.6f;

	/** 스폰 후 도약을 시작하기까지의 기본 지연 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry", meta = (ClampMin = "0.0", Units = "s"))
	float BaseDelay = 0.25f;

	/** 몬스터마다 0 ~ 이 값 사이에서 더해지는 무작위 지연 (초). 여러 마리가 동시에 뛰어들지 않게 한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry", meta = (ClampMin = "0.0", Units = "s"))
	float RandomDelay = 0.3f;

	/** 착지 후 AI를 다시 켜기 전 대기 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry", meta = (ClampMin = "0.0", Units = "s"))
	float LandingPause = 0.35f;

	/** 도약 중 몸을 숙이는 각도 (도). 창문(높이 90cm)보다 키가 큰 몬스터가 지나가도록 몸을 눕힌다. 0이면 세운 채로 이동. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry", meta = (ClampMin = "-90.0", ClampMax = "90.0"))
	float DivePitch = -75.0f;

	/** 같은 창으로 들어오는 몬스터끼리 겹쳐 착지하지 않도록 좌우로 벌리는 간격 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry", meta = (ClampMin = "0.0"))
	float LandingSpread = 50.0f;

	/** 착지 바닥을 찾는 최대 거리 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry", meta = (ClampMin = "100.0"))
	float FloorTraceDistance = 600.0f;

	/** 유리가 깨질 때 파편 세기 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Entry")
	float ImpactStrength = 1.2f;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EPhase : uint8 { Waiting, Flying, Landing };

	struct FEntry
	{
		TWeakObjectPtr<AMetropiaEnemyCharacterBase> Enemy;
		TWeakObjectPtr<AMetropiaTrainWindow> Window;
		EPhase Phase = EPhase::Waiting;
		double PhaseStartTime = 0.0;
		double StartDelay = 0.0;
		FVector Start = FVector::ZeroVector;
		FVector Control = FVector::ZeroVector;
		FVector End = FVector::ZeroVector;
		float HalfHeight = 0.0f;
		float Radius = 0.0f;
		bool bGlassBroken = false;
		bool bWasInvulnerable = false;
		ECollisionEnabled::Type OriginalCollision = ECollisionEnabled::QueryAndPhysics;
		FRotator UprightRotation = FRotator::ZeroRotator;
	};

	UFUNCTION()
	void HandleEnemySpawned(AMetropiaEnemyCharacterBase* Enemy);

	AMetropiaTrainWindow* AssignWindow(const FVector& SpawnLocation);
	FVector FindLandingCenter(const AMetropiaTrainWindow* Window, const AMetropiaEnemyCharacterBase* Enemy, const FVector& HorizontalOffset) const;
	UMetropiaTrainWindowBreakComponent* GetBreakComponent() const;

	void HoldEnemy(FEntry& Entry);
	void ReleaseEnemy(FEntry& Entry);
	// 풀로 돌아가거나 죽은 몬스터는 보이게 하거나 AI를 켜지 않고 충돌과 무적만 되돌린다.
	void AbortEntry(FEntry& Entry);

	TArray<FEntry> Entries;
	TMap<TWeakObjectPtr<AMetropiaTrainWindow>, int32> AssignedCounts;
	TWeakObjectPtr<AMetropiaEnemySpawnerActor> BoundSpawner;
	bool bArmed = false;
};
