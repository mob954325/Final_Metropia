/*
* [261027] 개찰구 앞을 오가는 배경 손님 매니저 추가
* [261027] 손님 CDO 메시 복사를 없애고 워커 BP 클래스 배열(WalkerClasses)을 스폰하도록 변경, 풀은 클래스별로 재사용
* [261027] Detour Crowd 모드(bUseNavCrowd) 추가: 워커가 직접 Crowd 에이전트가 되어 네비메시 위를 걷고 서로 회피. 스플라인 직접 이동은 폴백으로 유지
* @date 2026-10-27
*/

#include "MetropiaAmbientCrowdActor.h"

#include "MetropiaCookingCustomerSpawner.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Metropia/AI/MetropiaAmbientAgentController.h"

namespace MetropiaAmbientCrowd
{
	// 에디터에서 처음 배치했을 때 바로 보이는 기본 경로 길이(cm)
	constexpr float DefaultPathLength = 600.f;
}

AMetropiaAmbientCrowdActor::AMetropiaAmbientCrowdActor()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;

	WalkPath = CreateDefaultSubobject<USplineComponent>(TEXT("WalkPath"));
	WalkPath->SetupAttachment(RootSceneComponent);
	WalkPath->SetSplinePoints(
		{FVector::ZeroVector, FVector(MetropiaAmbientCrowd::DefaultPathLength, 0.f, 0.f)},
		ESplineCoordinateSpace::Local);
}

void AMetropiaAmbientCrowdActor::BeginPlay()
{
	BindToCustomerSpawner();
	Super::BeginPlay();

	bool bHasWalkerClass = false;
	for (const TSubclassOf<AMetropiaAmbientWalkerActor>& WalkerClass : WalkerClasses)
	{
		bHasWalkerClass |= WalkerClass != nullptr;
	}
	if (!bHasWalkerClass)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("MetropiaAmbientCrowdActor : WalkerClasses is empty, nobody will spawn. Set it to walker blueprints. Actor=%s"),
			*GetNameSafe(this));
	}

	if (bAutoStart)
	{
		StartCrowd();
	}
}

void AMetropiaAmbientCrowdActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bRunning = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}
	if (IsValid(CustomerSpawner))
	{
		CustomerSpawner->OnCustomerSpawnStartSignature.RemoveDynamic(this, &ThisClass::HandleBusinessStarted);
		CustomerSpawner->OnCustomerSpawnEndSignature.RemoveDynamic(this, &ThisClass::HandleBusinessEnded);
	}
	Super::EndPlay(EndPlayReason);
}

void AMetropiaAmbientCrowdActor::BindToCustomerSpawner()
{
	if (!IsValid(CustomerSpawner))
	{
		return;
	}

	CustomerSpawner->OnCustomerSpawnStartSignature.AddUniqueDynamic(this, &ThisClass::HandleBusinessStarted);
	CustomerSpawner->OnCustomerSpawnEndSignature.AddUniqueDynamic(this, &ThisClass::HandleBusinessEnded);
	MaxWalkers = FMath::Max(0, CustomerSpawner->IsRoundActive() ? OpenMaxWalkers : ClosedMaxWalkers);
}

void AMetropiaAmbientCrowdActor::HandleBusinessStarted(float Duration)
{
	MaxWalkers = FMath::Max(0, OpenMaxWalkers);
}

void AMetropiaAmbientCrowdActor::HandleBusinessEnded()
{
	// 초과 인원을 숨기지 않고 기존 스폰 타이머가 줄어든 한도를 적용하게 한다.
	MaxWalkers = FMath::Max(0, ClosedMaxWalkers);
}

void AMetropiaAmbientCrowdActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!ActiveWalkers.IsEmpty())
	{
		AdvanceWalkers(DeltaSeconds);
	}
}

void AMetropiaAmbientCrowdActor::StartCrowd()
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || bRunning)
	{
		return;
	}

	bRunning = true;
	ConsecutiveNavFailures = 0;
	bWarnedNavFallback = false;
	// 첫 워커는 바로 내보내고 이후는 랜덤 딜레이로 이어 간다.
	SpawnWalker();
	ScheduleNextSpawn();
}

void AMetropiaAmbientCrowdActor::StopCrowd()
{
	bRunning = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}

	for (int32 Index = ActiveWalkers.Num() - 1; Index >= 0; --Index)
	{
		ReturnToPool(Index);
	}
}

float AMetropiaAmbientCrowdActor::GetPathLength() const
{
	return IsValid(WalkPath) ? WalkPath->GetSplineLength() : 0.f;
}

FTransform AMetropiaAmbientCrowdActor::GetWalkerTransform(float Progress, float LateralOffset, bool bReverse) const
{
	if (!IsValid(WalkPath))
	{
		return GetActorTransform();
	}

	const float Length = WalkPath->GetSplineLength();
	const float Distance = FMath::Clamp(bReverse ? Length - Progress : Progress, 0.f, Length);

	FVector Direction = WalkPath->GetDirectionAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
	if (bReverse)
	{
		Direction = -Direction;
	}

	// 수직 성분은 버려 바닥 위에서 수평으로만 돌고 걷게 한다.
	const FVector FlatDirection = FVector(Direction.X, Direction.Y, 0.f).GetSafeNormal();
	const FVector Right(-FlatDirection.Y, FlatDirection.X, 0.f);
	const FVector Location = WalkPath->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World)
		+ Right * LateralOffset;
	const FRotator Rotation = FlatDirection.IsNearlyZero() ? GetActorRotation() : FlatDirection.Rotation();
	return FTransform(Rotation, Location);
}

int32 AMetropiaAmbientCrowdActor::GetWaypointCount() const
{
	return IsValid(WalkPath) ? WalkPath->GetNumberOfSplinePoints() : 0;
}

FVector AMetropiaAmbientCrowdActor::GetWaypointLocation(int32 WaypointIndex, bool bReverse, float LateralOffset) const
{
	const int32 Count = GetWaypointCount();
	if (Count <= 0)
	{
		return GetActorLocation();
	}

	const int32 LogicalIndex = FMath::Clamp(WaypointIndex, 0, Count - 1);
	const int32 SplineIndex = bReverse ? Count - 1 - LogicalIndex : LogicalIndex;

	FVector Direction = WalkPath->GetDirectionAtSplinePoint(SplineIndex, ESplineCoordinateSpace::World);
	if (bReverse)
	{
		Direction = -Direction;
	}

	// 좌우 오프셋은 GetWalkerTransform과 같은 방향 규칙(진행 방향의 오른쪽이 +)을 쓴다.
	const FVector FlatDirection = FVector(Direction.X, Direction.Y, 0.f).GetSafeNormal();
	const FVector Right(-FlatDirection.Y, FlatDirection.X, 0.f);
	return WalkPath->GetLocationAtSplinePoint(SplineIndex, ESplineCoordinateSpace::World) + Right * LateralOffset;
}

AMetropiaAmbientWalkerActor* AMetropiaAmbientCrowdActor::SpawnWalker()
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || GetPathLength() <= KINDA_SMALL_NUMBER || ActiveWalkers.Num() >= FMath::Max(0, MaxWalkers))
	{
		return nullptr;
	}

	TArray<UClass*> ValidClasses;
	for (const TSubclassOf<AMetropiaAmbientWalkerActor>& WalkerClass : WalkerClasses)
	{
		if (WalkerClass)
		{
			ValidClasses.Add(WalkerClass.Get());
		}
	}
	if (ValidClasses.IsEmpty())
	{
		return nullptr;
	}

	AMetropiaAmbientWalkerActor* Walker = AcquireWalker(ValidClasses[FMath::RandHelper(ValidClasses.Num())]);
	if (!IsValid(Walker))
	{
		return nullptr;
	}

	FMetropiaAmbientWalkerState State;
	State.Walker = Walker;
	State.Progress = 0.f;
	State.Speed = GetRandomSpeed();
	State.LateralOffset = FMath::FRandRange(-LateralOffsetRange, LateralOffsetRange);
	State.bReverse = bNextReverse;
	bNextReverse = !bNextReverse;

	PlaceWalker(State);
	Walker->SetActive(true);
	const int32 StateIndex = ActiveWalkers.Add(State);

	const bool bTryNavCrowd = bUseNavCrowd && GetWaypointCount() >= 2 && ConsecutiveNavFailures < MaxConsecutiveNavFailures;
	if (bTryNavCrowd)
	{
		if (BeginNavMovement(StateIndex))
		{
			ConsecutiveNavFailures = 0;
		}
		else
		{
			// 네비메시가 없거나 경로를 만들 수 없는 곳이다. 이 워커는 스플라인 이동으로 걷게 한다.
			++ConsecutiveNavFailures;
			if (!bWarnedNavFallback)
			{
				bWarnedNavFallback = true;
				UE_LOG(LogTemp, Warning,
					TEXT("MetropiaAmbientCrowdActor : nav crowd move request failed, walkers fall back to spline movement. Check that the navmesh covers WalkPath. Actor=%s"),
					*GetNameSafe(this));
			}
			FallBackToScripted(StateIndex);
		}
	}
	return Walker;
}

bool AMetropiaAmbientCrowdActor::BeginNavMovement(int32 StateIndex)
{
	if (!ActiveWalkers.IsValidIndex(StateIndex) || !IsValid(ActiveWalkers[StateIndex].Walker) || GetWaypointCount() < 2)
	{
		return false;
	}

	FMetropiaAmbientWalkerState& State = ActiveWalkers[StateIndex];
	AMetropiaAmbientWalkerActor* Walker = State.Walker;
	AMetropiaAmbientAgentController* Controller = Cast<AMetropiaAmbientAgentController>(Walker->GetController());
	if (!IsValid(Controller))
	{
		return false;
	}

	const FVector Start = GetWaypointLocation(0, State.bReverse, State.LateralOffset);
	const FVector ToNext = GetWaypointLocation(1, State.bReverse, State.LateralOffset) - Start;
	const FVector FlatToNext(ToNext.X, ToNext.Y, 0.f);
	const FRotator Facing = FlatToNext.IsNearlyZero() ? FRotator::ZeroRotator : FlatToNext.Rotation();

	// 출발점에 놓은 뒤 Crowd 에이전트로 켠다. 충돌이 켜지기 전에 옮겨 다른 것에 끼지 않게 한다.
	Walker->PlaceAtFeet(Start, Facing);
	Walker->SetWalkSpeed(State.Speed);
	Walker->SetNavDriven(true);
	Controller->ApplyCrowdSettings(CrowdSettings);
	// 풀에서 재사용되는 워커는 컨트롤러가 그대로라 이전 바인딩이 남아 있다. 중복되지 않게 다시 건다.
	Controller->OnLegFinished.RemoveAll(this);
	Controller->OnLegFinished.AddUObject(this, &ThisClass::HandleWalkerLegFinished);

	State.bNavDriven = true;
	State.NextWaypoint = 1;
	State.LegRetries = 0;
	State.ElapsedSeconds = 0.f;

	// 요청이 이미 도착 상태라면 완료 알림이 이 호출 안에서 바로 와서 상태가 바뀔 수 있으므로 이후에는 State를 건드리지 않는다.
	if (!RequestLeg(Walker))
	{
		const int32 FailedIndex = FindStateIndexByWalker(Walker);
		if (ActiveWalkers.IsValidIndex(FailedIndex))
		{
			ReleaseNavControl(ActiveWalkers[FailedIndex]);
		}
		return false;
	}
	return true;
}

bool AMetropiaAmbientCrowdActor::RequestLeg(AMetropiaAmbientWalkerActor* Walker)
{
	const int32 StateIndex = FindStateIndexByWalker(Walker);
	AMetropiaAmbientAgentController* Controller = IsValid(Walker) ? Cast<AMetropiaAmbientAgentController>(Walker->GetController()) : nullptr;
	if (!ActiveWalkers.IsValidIndex(StateIndex) || !IsValid(Controller))
	{
		return false;
	}

	// 목적지를 먼저 계산해 둔다. 이동 요청이 같은 호출 안에서 완료 알림을 보내 ActiveWalkers가 바뀔 수 있다.
	const FMetropiaAmbientWalkerState& State = ActiveWalkers[StateIndex];
	const FVector Destination = GetWaypointLocation(State.NextWaypoint, State.bReverse, State.LateralOffset);
	return Controller->MoveToWaypoint(Destination, FMath::Max(CrowdSettings.AcceptanceRadius, 1.f));
}

void AMetropiaAmbientCrowdActor::HandleWalkerLegFinished(AMetropiaAmbientWalkerActor* Walker, bool bSuccess)
{
	const int32 StateIndex = FindStateIndexByWalker(Walker);
	if (!ActiveWalkers.IsValidIndex(StateIndex) || !ActiveWalkers[StateIndex].bNavDriven)
	{
		// 이미 풀에 돌려보낸 워커가 늦게 보낸 알림이다.
		return;
	}

	FMetropiaAmbientWalkerState& State = ActiveWalkers[StateIndex];
	if (bSuccess)
	{
		State.LegRetries = 0;
		if (++State.NextWaypoint >= GetWaypointCount())
		{
			ReturnToPool(StateIndex);
			return;
		}
	}
	else if (++State.LegRetries > MaxLegRetries)
	{
		ReturnToPool(StateIndex);
		return;
	}

	if (!RequestLeg(Walker))
	{
		const int32 CurrentIndex = FindStateIndexByWalker(Walker);
		if (ActiveWalkers.IsValidIndex(CurrentIndex))
		{
			ReturnToPool(CurrentIndex);
		}
	}
}

void AMetropiaAmbientCrowdActor::ReleaseNavControl(FMetropiaAmbientWalkerState& State)
{
	State.bNavDriven = false;
	if (IsValid(State.Walker))
	{
		State.Walker->SetNavDriven(false);
	}
}

void AMetropiaAmbientCrowdActor::FallBackToScripted(int32 StateIndex)
{
	if (!ActiveWalkers.IsValidIndex(StateIndex))
	{
		return;
	}

	FMetropiaAmbientWalkerState& State = ActiveWalkers[StateIndex];
	ReleaseNavControl(State);
	State.Progress = 0.f;
	PlaceWalker(State);
}

int32 AMetropiaAmbientCrowdActor::FindStateIndexByWalker(const AActor* Walker) const
{
	if (!IsValid(Walker))
	{
		return INDEX_NONE;
	}

	return ActiveWalkers.IndexOfByPredicate([Walker](const FMetropiaAmbientWalkerState& State)
	{
		return State.Walker.Get() == Walker;
	});
}

AMetropiaAmbientWalkerActor* AMetropiaAmbientCrowdActor::AcquireWalker(UClass* WalkerClass)
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || !IsValid(WalkerClass))
	{
		return nullptr;
	}

	// 같은 클래스의 쉬는 워커를 먼저 재사용한다.
	for (int32 Index = PooledWalkers.Num() - 1; Index >= 0; --Index)
	{
		AMetropiaAmbientWalkerActor* Pooled = PooledWalkers[Index];
		if (!IsValid(Pooled))
		{
			PooledWalkers.RemoveAtSwap(Index);
		}
		else if (Pooled->GetClass() == WalkerClass)
		{
			PooledWalkers.RemoveAtSwap(Index);
			return Pooled;
		}
	}

	// 전체 수가 MaxWalkers를 넘지 않도록 클래스가 맞지 않는 쉬는 워커를 파괴해 자리를 만든다.
	const int32 TotalLimit = FMath::Max(0, MaxWalkers);
	while (!PooledWalkers.IsEmpty() && ActiveWalkers.Num() + PooledWalkers.Num() >= TotalLimit)
	{
		if (AMetropiaAmbientWalkerActor* Unused = PooledWalkers.Pop(EAllowShrinking::No))
		{
			Unused->Destroy();
		}
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<AMetropiaAmbientWalkerActor>(WalkerClass, GetActorLocation(), FRotator::ZeroRotator, SpawnParameters);
}

void AMetropiaAmbientCrowdActor::HandleSpawnTimer()
{
	if (!bRunning)
	{
		return;
	}

	// 최대 인원일 때는 이번 스폰만 건너뛰고 타이머는 이어 간다.
	SpawnWalker();
	ScheduleNextSpawn();
}

void AMetropiaAmbientCrowdActor::ScheduleNextSpawn()
{
	UWorld* World = GetWorld();
	if (!bRunning || !IsValid(World))
	{
		return;
	}

	World->GetTimerManager().SetTimer(SpawnTimerHandle, this, &ThisClass::HandleSpawnTimer, GetRandomSpawnDelay(), false);
}

float AMetropiaAmbientCrowdActor::GetRandomSpawnDelay() const
{
	// 최솟값과 최댓값이 뒤집혀 설정되어도 동작하도록 정렬한다. 0초 타이머는 등록되지 않으므로 항상 0보다 크게 만든다.
	const float MinDelay = FMath::Min(SpawnDelayMin, SpawnDelayMax);
	const float MaxDelay = FMath::Max(SpawnDelayMin, SpawnDelayMax);
	return FMath::Max(FMath::FRandRange(MinDelay, MaxDelay), KINDA_SMALL_NUMBER);
}

float AMetropiaAmbientCrowdActor::GetRandomSpeed() const
{
	const float MinSpeed = FMath::Min(WalkSpeedMin, WalkSpeedMax);
	const float MaxSpeed = FMath::Max(WalkSpeedMin, WalkSpeedMax);
	return FMath::Max(FMath::FRandRange(MinSpeed, MaxSpeed), 1.f);
}

void AMetropiaAmbientCrowdActor::AdvanceWalkers(float DeltaSeconds)
{
	const float Length = GetPathLength();
	// 뒤에서부터 돌아 도착한 워커를 지워도 인덱스가 밀리지 않게 한다.
	for (int32 Index = ActiveWalkers.Num() - 1; Index >= 0; --Index)
	{
		FMetropiaAmbientWalkerState& State = ActiveWalkers[Index];
		if (!IsValid(State.Walker))
		{
			ActiveWalkers.RemoveAtSwap(Index);
			continue;
		}

		if (State.bNavDriven)
		{
			// 이동은 Detour Crowd가 한다. 너무 오래 걸리는(갇힌) 워커만 정리한다.
			State.ElapsedSeconds += DeltaSeconds;
			if (StuckTimeoutSeconds > 0.f && State.ElapsedSeconds > StuckTimeoutSeconds)
			{
				ReturnToPool(Index);
			}
			continue;
		}

		State.Progress += State.Speed * DeltaSeconds;
		if (State.Progress >= Length)
		{
			ReturnToPool(Index);
			continue;
		}

		PlaceWalker(State);
	}
}

void AMetropiaAmbientCrowdActor::ReturnToPool(int32 ActiveIndex)
{
	if (!ActiveWalkers.IsValidIndex(ActiveIndex))
	{
		return;
	}

	// 풀에 쉬는 워커는 Crowd에 참여하지 않고 충돌도 없어야 한다.
	ReleaseNavControl(ActiveWalkers[ActiveIndex]);
	if (AMetropiaAmbientWalkerActor* Walker = ActiveWalkers[ActiveIndex].Walker)
	{
		Walker->SetActive(false);
		PooledWalkers.Add(Walker);
	}
	ActiveWalkers.RemoveAtSwap(ActiveIndex);
}

void AMetropiaAmbientCrowdActor::PlaceWalker(const FMetropiaAmbientWalkerState& State) const
{
	if (IsValid(State.Walker))
	{
		const FTransform Transform = GetWalkerTransform(State.Progress, State.LateralOffset, State.bReverse);
		// 스플라인은 바닥 높이이므로 캡슐 중심이 아니라 발을 그 위치에 놓는다.
		State.Walker->PlaceAtFeet(Transform.GetLocation(), Transform.Rotator());
	}
}
