/*
* [261029] 플레이어 없이 열차가 승강장에 도착하고 열차 안 몬스터가 내리는 자동 도착 액터 추가
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaTrainAutoArrivalActor.generated.h"

class AMetropiaEnemyCharacterBase;
class AMetropiaTrainArea;
class ATriggerBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTrainDisembarkFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTrainPassengersCleared);

/** 열차에 태울 몬스터 종류와 마릿수 */
USTRUCT(BlueprintType)
struct FMetropiaTrainPassengerSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival")
	TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival", meta = (ClampMin = "0"))
	int32 Count = 1;
};

/**
 * 열차 문 하나의 하차 경로. (언리얼은 배열 안에 배열을 둘 수 없어 경로를 구조체로 감싼다.)
 * 열차가 도착 위치에 정차한 상태 기준으로 월드에 배치한 웨이포인트(TargetPoint 등)를 순서대로 지정한다. (열차 안 문 앞 -> 문밖 승강장)
 */
USTRUCT(BlueprintType)
struct FMetropiaTrainDisembarkRoute
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival")
	TArray<TObjectPtr<AActor>> Waypoints;
};

/**
 * @brief 플레이어 없이 열차가 승강장에 도착하고, 열차 안에서 대기하던 몬스터가 내리는 연출 액터
 * @details
 *  트리거 박스 겹침 또는 BP에서 StartAutoArrival()을 호출하면 다음이 진행된다. (서버 전용)
 *   1. 열차 안 SpawnPoints에서 몬스터를 소환하고 추격 차단 + BT 정지 + 열차 바닥에 태운다.
 *   2. TargetTrain->MoveToButtonPoint()로 열차를 승강장에 도착시킨다.
 *   3. 열차가 정차해 문이 열리면(OnTrainArrived) DisembarkStartDelay 뒤 ReleaseInterval 간격으로 한 마리씩 하차시킨다.
 *      DisembarkRoutes가 있으면 BT는 정지한 채 가장 가까운 문의 경로를 골라 웨이포인트를 순서대로 직선으로 걸어 나가고(navmesh를 쓰지 않는다),
 *      마지막 웨이포인트에 닿으면 추격 차단을 풀고 플레이어를 추격 대상으로 지정한 뒤 BT를 재개한다.
 *      쓸 수 있는 경로가 없으면 도착 후 바로 BT를 재개한다. 이 경우 이동은 BT의 navmesh 추격이 맡는다.
 *   4. 모든 몬스터가 열차 영역 밖으로 나갔거나 죽으면(또는 DisembarkTimeout이 지나면) OnDisembarkFinished를 알린다.
 *      끝날 때 아직 풀어 주지 않은 몬스터는 함께 푼다.
 *   5. 소환한 몬스터 중 살아 있는 수가 ClearThreshold 이하가 되면 OnPassengersCleared를 한 번 알린다. (스포너의 ClearThreshold와 같다.)
 *      호출 버튼은 이 신호와 웨이브 전멸을 모두 기다린 뒤 자기 열차를 부른다.
 *
 *  전제: 하차 시점에 월드에 플레이어가 있어야 추격한다. (없으면 경고 로그 후 BT만 재개한다.)
 *  SpawnPoints는 열차가 Start 지점에 있을 때의 모습 그대로 열차 안에 배치한다. BeginPlay에 열차 기준 상대 위치로 저장한다.
 *  열차가 움직이는 액터라 navmesh는 도착 위치(ButtonPoint)에서 열차 바닥과 문 통로가 이어지도록 준비해야 한다.
 */
UCLASS()
class METROPIA_API AMetropiaTrainAutoArrivalActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaTrainAutoArrivalActor();

	// 하차 경로를 걷는 몬스터가 있을 때만 켜진다. (직접 이동 구현)
	virtual void Tick(float DeltaTime) override;

	// 자동 도착을 시작한다. 진행 중이거나 bOneShot으로 이미 끝났으면 false. (서버 전용)
	UFUNCTION(BlueprintCallable, Category = "TrainAutoArrival")
	bool StartAutoArrival();

	// 시작한 뒤 하차가 끝나기 전인지 여부
	UFUNCTION(BlueprintPure, Category = "TrainAutoArrival")
	bool IsRunning() const { return Phase == EPhase::Riding || Phase == EPhase::Disembarking; }

	// 이번 실행에서 열차에 태운 몬스터 수 (소환에 실패한 것은 세지 않는다.)
	UFUNCTION(BlueprintPure, Category = "TrainAutoArrival")
	int32 GetPassengerCount() const { return PassengerList.Num(); }

	// 이번 실행에서 소환한 몬스터 중 아직 살아 있는 수 (죽거나 사라지거나 풀로 돌아간 것은 세지 않는다.)
	UFUNCTION(BlueprintPure, Category = "TrainAutoArrival")
	int32 GetAlivePassengerCount() const;

	// 모든 몬스터가 열차 밖으로 나갔거나 DisembarkTimeout이 지나면 한 번 호출된다.
	UPROPERTY(BlueprintAssignable, Category = "TrainAutoArrival|Events")
	FOnTrainDisembarkFinished OnDisembarkFinished;

	// 소환한 몬스터 중 살아 있는 수가 ClearThreshold 이하가 되면 한 번 호출된다. 소환한 몬스터가 없으면 시작 직후 호출된다.
	// 하차 완료와 무관하다. (열차 안에서 죽여도, 하차한 뒤 죽여도 호출된다.)
	UPROPERTY(BlueprintAssignable, Category = "TrainAutoArrival|Events")
	FOnTrainPassengersCleared OnPassengersCleared;

	// 열차를 부른 순간 (스크린도어 조명 점등 등 도착 전 연출을 BP에서 구현한다.)
	UFUNCTION(BlueprintImplementableEvent, Category = "TrainAutoArrival")
	void OnAutoArrivalStarted();

	// 열차가 정차해 문이 열린 순간 (스크린도어 문 열기 등을 BP에서 구현한다.)
	UFUNCTION(BlueprintImplementableEvent, Category = "TrainAutoArrival")
	void OnTrainArrivedAtStation();

	// 자동 도착으로 부를 열차
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival")
	TObjectPtr<AMetropiaTrainArea> TargetTrain;

	// 지정하면 이 박스에 겹칠 때 StartAutoArrival()을 호출한다. 비워두면 BP 호출로만 시작한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "TrainAutoArrival")
	TObjectPtr<ATriggerBox> TriggerBox;

	// true면 플레이어 조종 폰이 겹칠 때만 시작한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival")
	bool bTriggerByPlayerOnly = true;

	// true면 한 번만 실행한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival")
	bool bOneShot = true;

	// 열차에 태울 몬스터 목록. SpawnPoints를 순서대로 돌려 가며 배치한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Passengers")
	TArray<FMetropiaTrainPassengerSpec> Passengers;

	// 열차 안 소환 위치. 열차가 Start 지점에 있을 때의 모습 그대로 열차 안에 배치한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "TrainAutoArrival|Passengers")
	TArray<TObjectPtr<AActor>> SpawnPoints;

	// 열차 도착 후 첫 몬스터를 풀어 주기까지의 지연 (초). 문 열리는 연출 시간에 맞춘다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark", meta = (ClampMin = "0.0", Units = "s"))
	float DisembarkStartDelay = 0.5f;

	// 몬스터를 하나씩 풀어 주는 간격 (초). 0이면 한꺼번에 푼다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark", meta = (ClampMin = "0.0", Units = "s"))
	float ReleaseInterval = 0.4f;

	// 열차 도착 후 하차 완료를 기다리는 최대 시간 (초). 0이면 제한 없이 기다린다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark", meta = (ClampMin = "0.0", Units = "s"))
	float DisembarkTimeout = 20.f;

	// 살아 있는 몬스터가 이 수 이하가 되면 OnPassengersCleared를 알린다. (스포너의 ClearThreshold와 같다. 0이면 전멸)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark", meta = (ClampMin = "0"))
	int32 ClearThreshold = 0;

	// 문별 하차 경로. 경로 하나가 문 하나다. (열차 안 문 앞 -> 문밖 승강장)
	// 몬스터는 걷기를 시작할 때 자기 위치에서 수평 거리가 가장 가까운 경로의 첫 웨이포인트를 골라(같으면 앞 번호),
	// navmesh 없이 그 경로의 점들을 직선으로 걸어 나간 뒤 BT 추격을 시작한다. 높이(Z)는 무시하고 수평 위치만 쓴다.
	// 유효한 웨이포인트가 하나도 없는 경로는 건너뛴다. 쓸 수 있는 경로가 하나도 없으면 도착 후 바로 BT 추격으로 하차한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark")
	TArray<FMetropiaTrainDisembarkRoute> DisembarkRoutes;

	// 하차 경로를 걷는 속도. 0이면 몬스터의 현재 최대 속도를 그대로 쓴다. BT가 재개되면 BT가 속도를 다시 정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark", meta = (ClampMin = "0.0", Units = "cm/s"))
	float DisembarkWalkSpeed = 250.f;

	// 웨이포인트에서 이 거리(수평) 안으로 들어오면 도착한 것으로 보고 다음 웨이포인트로 넘어간다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark", meta = (ClampMin = "1.0", Units = "cm"))
	float WaypointAcceptRadius = 80.f;

	// 같은 문(경로)을 쓰는 몬스터끼리 경로 진행 방향의 수직으로 -간격/0/+간격 순서로 벌려 같은 점에서 서로 막히지 않게 한다. 0이면 같은 점을 향한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark", meta = (ClampMin = "0.0", Units = "cm"))
	float RouteSpread = 60.f;

	// 이 시간(초) 동안 웨이포인트까지 거리가 줄지 않으면 막힌 것으로 보고 다음 웨이포인트로 건너뛴다. (마지막이면 그 자리에서 해제) 0이면 건너뛰지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainAutoArrival|Disembark", meta = (ClampMin = "0.0", Units = "s"))
	float WalkStuckTimeout = 3.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 자동화 테스트에서 소환/대기/하차 집계 내부 상태를 검증한다.
	friend class FTrainAutoArrivalDisembarkTest;
	friend class FTrainAutoArrivalTimeoutTest;
	friend class FTrainAutoArrivalNoPlayerTest;
	friend class FTrainAutoArrivalClearThresholdTest;
	friend class FTrainCallPassengerGateTest;
	friend class FTrainAutoArrivalRouteTest;

	enum class EPhase : uint8 { Idle, Riding, Disembarking, Done };

	struct FPassenger
	{
		TWeakObjectPtr<AMetropiaEnemyCharacterBase> Enemy;
		bool bReleased = false; // BT 재개까지 끝남 (걷는 중이면 아직 false)
		bool bWalking = false;  // 하차 경로를 걷는 중
		int32 RouteIndex = 0;   // RouteSets에서 고른 문(경로) 번호
		int32 WaypointIndex = 0;
		double BestDistance = 0.0; // 현재 웨이포인트까지 가장 가까웠던 수평 거리. 막힘 판정에 쓴다.
		float StuckTime = 0.f;
		float SpreadOffset = 0.f;
		FVector WalkStart = FVector::ZeroVector;
		bool bFinished = false; // 하차 집계에서 제외됨 (열차 밖으로 나갔거나, 죽거나 풀로 돌아감)
		bool bGone = false;     // 파괴되거나 풀로 돌아가 이번 실행에서 영구히 빠짐. 풀에서 다시 나온 몬스터를 살아 있는 것으로 세지 않는다.
	};

	UFUNCTION()
	void OnTriggerBoxOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UFUNCTION()
	void OnTrainArrived();

	// SpawnPoints를 열차 기준 상대 변환으로 저장한다. (한 번만. 열차가 지정돼 있어야 한다.)
	void CaptureSpawnTransforms();

	// 열차 안 SpawnPoints에서 몬스터를 소환하고 대기시킨다. 대기시킨 마릿수를 돌려준다.
	int32 SpawnPassengers();
	bool HoldPassenger(AMetropiaEnemyCharacterBase* Enemy);
	void ReleasePassenger(FPassenger& Passenger);

	// 소환한 몬스터의 사망/파괴/풀 반납을 받아 살아 있는 수를 다시 센다.
	void BindPassenger(AMetropiaEnemyCharacterBase* Enemy);
	void UnbindPassengers();
	void MarkPassengerGone(AMetropiaEnemyCharacterBase* Enemy);
	void CheckPassengersCleared();

	UFUNCTION()
	void OnPassengerDead();

	UFUNCTION()
	void OnPassengerDestroyed(AActor* DestroyedActor);

	void OnPassengerReleased(AMetropiaEnemyCharacterBase* Enemy);

	// 하차를 시작시킨다. 하차 경로가 있으면 걷기를 시작하고, 없으면 바로 ReleasePassenger로 BT를 재개한다.
	void LaunchPassenger(FPassenger& Passenger);
	void StepWalkers(float DeltaTime);

	void BeginRelease();
	void ReleaseNextPassengers();
	void CheckDisembarked();
	void OnDisembarkTimeout();
	void FinishDisembark();
	void UnbindTrain();
	void ClearTimers();

	EPhase Phase = EPhase::Idle;
	TArray<FPassenger> PassengerList;

	// 열차가 도착할 때 DisembarkRoutes에서 뽑은, 유효한 웨이포인트가 있는 경로별 월드 위치. (경로 번호는 DisembarkRoutes와 다를 수 있다.)
	TArray<TArray<FVector>> RouteSets;

	// 경로별로 몇 마리가 그 문을 골랐는지. 같은 문을 쓰는 몬스터끼리 간격을 벌리는 데 쓴다.
	TArray<int32> RouteUseCounts;
	bool bPassengersClearedBroadcast = false;
	int32 NextReleaseIndex = 0;

	// SpawnPoints의 열차 기준 상대 변환. BeginPlay(열차가 지정돼 있으면) 또는 첫 시작 때 저장한다.
	TArray<FTransform> LocalSpawnTransforms;
	bool bSpawnTransformsCaptured = false;

	FTimerHandle StartDelayTimer;
	FTimerHandle ReleaseTimer;
	FTimerHandle CheckTimer;
	FTimerHandle TimeoutTimer;
};
