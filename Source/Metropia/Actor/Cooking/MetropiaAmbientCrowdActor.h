/*
* [261027] 개찰구 앞을 오가는 배경 손님 매니저 추가
* [261027] 손님 CDO 메시 복사를 없애고 워커 BP 클래스 배열(WalkerClasses)을 스폰하도록 변경, 풀은 클래스별로 재사용
* [261027] Detour Crowd 모드(bUseNavCrowd) 추가: 워커가 직접 Crowd 에이전트가 되어 네비메시 위를 걷고 서로 회피. 스플라인 직접 이동은 폴백으로 유지
* @date 2026-10-27
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaAmbientWalkerActor.h"
#include "Metropia/AI/MetropiaAmbientAgentController.h"
#include "MetropiaAmbientCrowdActor.generated.h"

class USplineComponent;
class AMetropiaCookingCustomerSpawner;

/**
 * @brief 스플라인 위를 걷는 워커 하나의 이동 상태
 */
USTRUCT()
struct FMetropiaAmbientWalkerState
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<AMetropiaAmbientWalkerActor> Walker;

	// 출발점에서 걸어온 거리(cm). 반대 방향 워커도 0에서 시작해 경로 길이에서 끝난다.
	float Progress = 0.f;
	float Speed = 0.f;
	// 진행 방향 기준 오른쪽(+)/왼쪽(-)으로 벌린 거리(cm)
	float LateralOffset = 0.f;
	bool bReverse = false;

	// true면 워커가 Detour Crowd 에이전트로 네비메시 위에서 걷고, false면 매니저가 스플라인을 따라 직접 옮긴다.
	bool bNavDriven = false;
	// 다음에 향할 경유 지점(걷는 순서 기준 인덱스). 0은 출발점이다.
	int32 NextWaypoint = 1;
	// 현재 구간 이동을 다시 요청한 횟수
	int32 LegRetries = 0;
	// Detour Crowd 이동을 시작한 뒤 흐른 시간(초). 갇힌 워커를 정리하는 데 쓴다.
	float ElapsedSeconds = 0.f;
};

/**
 * @brief 개찰구 앞 통로를 오가는 배경 손님 매니저
 * @details 레벨에 하나 배치하고 WalkPath 스플라인을 통로에 맞춘다. 양 끝에서 번갈아 워커를 꺼내 반대편 끝까지 걷게 하고,
 *			도착한 워커는 파괴하지 않고 풀에 돌려보냈다가 다음 스폰에서 재사용한다. 이동은 매니저 틱 하나가 모두 처리한다.
 *			외형은 WalkerClasses의 워커 BP가 정한다. 재사용할 때마다 워커의 OnWalkerActivated가 호출되므로
 *			옷 색 랜덤 같은 로직을 거기에 두면 한 바퀴마다 새 외형이 된다.
 */
UCLASS()
class METROPIA_API AMetropiaAmbientCrowdActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaAmbientCrowdActor();

	// 배경 손님이 걷는 경로. 시작점에서 끝점 방향과 그 반대 방향으로 번갈아 걷는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USplineComponent> WalkPath;

	// 스폰할 워커 BP 클래스들(AMetropiaAmbientWalkerActor 상속). 스폰마다 하나를 랜덤으로 고른다. 비어 있으면 스폰하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd")
	TArray<TSubclassOf<AMetropiaAmbientWalkerActor>> WalkerClasses;

	// 레벨 시작 시 자동으로 스폰을 시작한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd")
	bool bAutoStart = true;

	// 동시에 걸을 수 있는 최대 인원. 0 이하면 아무도 스폰하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="0", UIMin="0", UIMax="30"))
	int32 MaxWalkers = 10;

	// 지정하면 영업 상태에 따라 MaxWalkers를 바꾼다. 미지정 시 기존 값을 유지한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|AmbientCrowd|Business")
	TObjectPtr<AMetropiaCookingCustomerSpawner> CustomerSpawner;

	// 영업 중 동시에 걸을 수 있는 최대 인원
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd|Business", meta=(ClampMin="0", UIMin="0", UIMax="30"))
	int32 OpenMaxWalkers = 5;

	// 영업 전후 최대 인원. 마감 시 기존 워커는 경로를 끝까지 걷는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd|Business", meta=(ClampMin="0", UIMin="0", UIMax="30"))
	int32 ClosedMaxWalkers = 2;

	// 워커 사이 스폰 딜레이(초)의 최솟값. 스폰 때마다 [SpawnDelayMin, SpawnDelayMax] 사이에서 랜덤으로 정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="0.0", Units="s"))
	float SpawnDelayMin = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="0.0", Units="s"))
	float SpawnDelayMax = 4.0f;

	// 걷는 속도(cm/s)의 최솟값/최댓값. 워커마다 그 사이에서 랜덤으로 정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="0.0", Units="cm/s"))
	float WalkSpeedMin = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="0.0", Units="cm/s"))
	float WalkSpeedMax = 160.f;

	// 경로 중심에서 좌우로 벌어지는 최대 거리(cm). 워커마다 [-값, +값] 사이에서 랜덤으로 정해 한 줄로 겹쳐 걷지 않게 한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd", meta=(ClampMin="0.0", Units="cm"))
	float LateralOffsetRange = 40.f;

	// 켜면 워커가 직접 네비메시 위를 걷고 Detour Crowd로 서로를 피한다. WalkPath의 스플라인 포인트가
	// 순서대로 경유 지점이 된다. 끄면 매니저가 스플라인을 따라 직접 옮긴다(회피 없음).
	// 켠 상태에서 네비메시가 없어 이동을 요청할 수 없으면 그 워커는 스플라인 이동으로 대신하고, 연달아 실패하면 이번 실행에서는 켜지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd|NavCrowd")
	bool bUseNavCrowd = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd|NavCrowd", meta=(EditCondition="bUseNavCrowd"))
	FMetropiaAmbientCrowdSettings CrowdSettings;

	// 에이전트가 이 시간(초) 안에 끝까지 가지 못하면 갇힌 것으로 보고 풀에 돌려보낸다. 0 이하면 확인하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|AmbientCrowd|NavCrowd",
		meta=(EditCondition="bUseNavCrowd", ClampMin="0.0", Units="s"))
	float StuckTimeoutSeconds = 90.f;

	// 스폰을 시작한다. 이미 시작했거나 걸을 수 없는 상태면 아무것도 하지 않는다.
	UFUNCTION(BlueprintCallable, Category="Cooking|AmbientCrowd")
	void StartCrowd();

	// 스폰을 멈추고 걷던 워커를 모두 풀에 돌려보낸다(숨김).
	UFUNCTION(BlueprintCallable, Category="Cooking|AmbientCrowd")
	void StopCrowd();

	UFUNCTION(BlueprintPure, Category="Cooking|AmbientCrowd")
	int32 GetActiveWalkerCount() const { return ActiveWalkers.Num(); }

	// 걷기 경로의 길이(cm)
	UFUNCTION(BlueprintPure, Category="Cooking|AmbientCrowd")
	float GetPathLength() const;

	// 출발점에서 Progress만큼 걸어온 워커의 월드 변환. bReverse면 경로 끝에서 시작점 쪽으로 걷는다.
	FTransform GetWalkerTransform(float Progress, float LateralOffset, bool bReverse) const;

	// 걷는 순서 기준 WaypointIndex번째 경유 지점의 월드 위치. 0은 출발점이고 bReverse면 스플라인 끝에서부터 센다.
	// LateralOffset(cm)은 진행 방향 오른쪽(+)으로 벌린다.
	FVector GetWaypointLocation(int32 WaypointIndex, bool bReverse, float LateralOffset) const;

	// 경유 지점 수. 스플라인 포인트 수와 같다.
	int32 GetWaypointCount() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	// 자동화 테스트에서 스폰/이동/풀 흐름에 접근한다.
	friend class FMetropiaAmbientCrowdSpawnTest;
	friend class FMetropiaAmbientCrowdBusinessTest;
	friend class FMetropiaAmbientCrowdWalkTest;
	friend class FMetropiaAmbientCrowdRecycleTest;
	friend class FMetropiaAmbientCrowdNavFallbackTest;
	friend class FMetropiaAmbientCrowdNavLegTest;

	// 연달아 이 횟수만큼 첫 이동 요청이 실패하면 이번 실행에서는 Detour Crowd를 쓰지 않는다.
	static constexpr int32 MaxConsecutiveNavFailures = 3;
	// 한 구간 이동이 실패했을 때 다시 요청하는 최대 횟수
	static constexpr int32 MaxLegRetries = 2;

	// 워커를 하나 걷게 한다. 풀에 쉬는 워커가 있으면 재사용한다. 최대 인원이거나 경로/워커 클래스가 없으면 nullptr.
	AMetropiaAmbientWalkerActor* SpawnWalker();
	// WalkerClass의 워커를 풀에서 꺼내거나 새로 만든다. 전체 수가 MaxWalkers를 넘지 않게 클래스가 맞지 않는 쉬는 워커는 파괴한다.
	AMetropiaAmbientWalkerActor* AcquireWalker(UClass* WalkerClass);
	// 시작 이벤트를 놓쳤더라도 구독 직후 현재 라운드 상태를 반영한다.
	void BindToCustomerSpawner();

	UFUNCTION()
	void HandleBusinessStarted(float Duration);

	UFUNCTION()
	void HandleBusinessEnded();

	void HandleSpawnTimer();
	void ScheduleNextSpawn();
	float GetRandomSpawnDelay() const;
	float GetRandomSpeed() const;

	// 모든 활성 워커를 DeltaSeconds만큼 걷게 하고 도착한 워커를 풀에 돌려보낸다.
	void AdvanceWalkers(float DeltaSeconds);
	void ReturnToPool(int32 ActiveIndex);
	void PlaceWalker(const FMetropiaAmbientWalkerState& State) const;

	// 활성 워커 StateIndex를 출발점에 놓고 Detour Crowd 에이전트로 켠 뒤 첫 구간 이동을 요청한다. 컨트롤러가 없거나 요청이
	// 실패하면 Crowd 모드를 도로 끄고 false를 반환한다(워커는 그대로 남는다).
	bool BeginNavMovement(int32 StateIndex);
	// 워커의 다음 경유 지점으로 이동을 요청한다. 요청 자체가 실패하면 false.
	bool RequestLeg(AMetropiaAmbientWalkerActor* Walker);
	// 구간 이동이 끝났을 때 다음 구간을 요청하거나, 끝까지 갔으면 풀에 돌려보낸다. 실패하면 다시 요청하고 한도를 넘으면 풀에 돌려보낸다.
	void HandleWalkerLegFinished(AMetropiaAmbientWalkerActor* Walker, bool bSuccess);
	// 워커의 Detour Crowd 모드를 끈다. 이동을 멈추고 충돌과 CharacterMovement가 꺼진다.
	void ReleaseNavControl(FMetropiaAmbientWalkerState& State);
	// Crowd 이동을 포기하고 그 워커를 스플라인 이동으로 바꿔 출발점에서 다시 걷게 한다.
	void FallBackToScripted(int32 StateIndex);
	int32 FindStateIndexByWalker(const AActor* Walker) const;

	UPROPERTY(Transient)
	TArray<FMetropiaAmbientWalkerState> ActiveWalkers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AMetropiaAmbientWalkerActor>> PooledWalkers;

	FTimerHandle SpawnTimerHandle;
	bool bRunning = false;
	// 다음 스폰이 반대 방향(끝점에서 시작점)인지. 스폰마다 번갈아 바뀐다.
	bool bNextReverse = false;

	// 첫 이동 요청이 연달아 실패한 횟수. 성공하면 0으로 돌아간다.
	int32 ConsecutiveNavFailures = 0;
	bool bWarnedNavFallback = false;
};
