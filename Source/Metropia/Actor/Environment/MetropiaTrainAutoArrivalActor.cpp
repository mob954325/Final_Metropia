#include "Metropia/Actor/Environment/MetropiaTrainAutoArrivalActor.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/TriggerBox.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Environment/MetropiaTrainArea.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Enemy/MetropiaEnemyPoolSubsystem.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "TimerManager.h"

namespace
{
	const FString TrainPassengerLogicReason(TEXT("TrainAutoArrivalHold"));
	constexpr float DisembarkCheckInterval = 0.2f;

	// 웨이포인트까지 거리가 이 값(cm) 이상 줄어야 진행한 것으로 본다. 막힘 판정에 쓴다.
	constexpr double WalkProgressTolerance = 10.0;

	// 걷는 방향으로 몸을 돌리는 속도 (도/초)
	constexpr float WalkTurnRate = 540.f;

	bool IsPassengerGone(const AMetropiaEnemyCharacterBase* Enemy)
	{
		// 사라졌거나 죽었거나 풀로 돌아간 몬스터는 하차 집계에서 제외한다.
		return !IsValid(Enemy) || Enemy->IsPooledIdle() || IMetropiaCombatInterface::Execute_IsDead(Enemy);
	}

	// AI 컨트롤러의 ReevaluateSight와 같은 방법으로 플레이어를 찾는다. (컨트롤러가 아직 빙의하지 않은 캐릭터도 찾는다.)
	AMetropiaCharacter* FindPlayerCharacter(UWorld* World)
	{
		AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
		if (IsValid(Player) || !World)
		{
			return Player;
		}

		for (TActorIterator<AMetropiaCharacter> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				return *It;
			}
		}
		return nullptr;
	}
}

AMetropiaTrainAutoArrivalActor::AMetropiaTrainAutoArrivalActor()
{
	// 하차 경로를 걷는 몬스터가 있을 때만 틱을 켠다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

void AMetropiaTrainAutoArrivalActor::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	CaptureSpawnTransforms();

	if (IsValid(TriggerBox))
	{
		TriggerBox->OnActorBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnTriggerBoxOverlap);
	}
}

void AMetropiaTrainAutoArrivalActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearTimers();
	UnbindTrain();
	UnbindPassengers();

	if (IsValid(TriggerBox))
	{
		TriggerBox->OnActorBeginOverlap.RemoveDynamic(this, &ThisClass::OnTriggerBoxOverlap);
	}

	// 액터가 지워지면 아직 풀어 주지 않은 몬스터는 영원히 멈춰 있게 되므로 함께 치운다.
	if (EndPlayReason == EEndPlayReason::Destroyed)
	{
		for (const FPassenger& Passenger : PassengerList)
		{
			if (!Passenger.bReleased && Passenger.Enemy.IsValid())
			{
				UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Passenger.Enemy.Get());
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}

bool AMetropiaTrainAutoArrivalActor::StartAutoArrival()
{
	if (!HasAuthority() || !IsValid(TargetTrain) || !GetWorld())
	{
		return false;
	}

	if (IsRunning() || (Phase == EPhase::Done && bOneShot))
	{
		return false;
	}

	UnbindPassengers();
	PassengerList.Reset();
	NextReleaseIndex = 0;
	bPassengersClearedBroadcast = false;

	CaptureSpawnTransforms();
	SpawnPassengers();

	TargetTrain->OnTrainArrived.AddUniqueDynamic(this, &ThisClass::OnTrainArrived);
	Phase = EPhase::Riding;

	OnAutoArrivalStarted();
	TargetTrain->MoveToButtonPoint();

	// 소환한 몬스터가 없거나 임계값 이하면 여기서 바로 알린다. 리스너가 시작 상태를 모두 볼 수 있도록 마지막에 확인한다.
	CheckPassengersCleared();
	return true;
}

void AMetropiaTrainAutoArrivalActor::CaptureSpawnTransforms()
{
	if (bSpawnTransformsCaptured || !IsValid(TargetTrain))
	{
		return;
	}

	bSpawnTransformsCaptured = true;

	// 열차는 이동하는 액터이므로 소환 위치를 열차 기준 상대 변환으로 저장해 두고, 소환 시점의 열차 위치에 다시 얹는다.
	const FTransform TrainTransform(TargetTrain->GetActorRotation(), TargetTrain->GetActorLocation());
	LocalSpawnTransforms.Reset();
	for (const TObjectPtr<AActor>& SpawnPoint : SpawnPoints)
	{
		if (IsValid(SpawnPoint))
		{
			const FTransform PointTransform(SpawnPoint->GetActorRotation(), SpawnPoint->GetActorLocation());
			LocalSpawnTransforms.Add(PointTransform.GetRelativeTransform(TrainTransform));
		}
	}
}

void AMetropiaTrainAutoArrivalActor::OnTriggerBoxOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!IsValid(Pawn) || (bTriggerByPlayerOnly && !Pawn->IsPlayerControlled()))
	{
		return;
	}

	StartAutoArrival();
}

int32 AMetropiaTrainAutoArrivalActor::SpawnPassengers()
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(TargetTrain))
	{
		return 0;
	}

	if (LocalSpawnTransforms.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("TrainAutoArrival %s: SpawnPoints가 비어 있어 몬스터를 소환하지 않는다."), *GetName());
		return 0;
	}

	const FTransform TrainTransform(TargetTrain->GetActorRotation(), TargetTrain->GetActorLocation());
	UMetropiaEnemyPoolSubsystem* EnemyPool = World->GetSubsystem<UMetropiaEnemyPoolSubsystem>();

	int32 PointIndex = 0;
	for (const FMetropiaTrainPassengerSpec& Spec : Passengers)
	{
		if (!Spec.EnemyClass)
		{
			continue;
		}

		for (int32 Index = 0; Index < Spec.Count; ++Index)
		{
			// 몬스터끼리 겹쳐 소환에 실패하지 않도록 소환 위치를 돌려 가며 쓴다.
			const FTransform SpawnTransform = LocalSpawnTransforms[PointIndex % LocalSpawnTransforms.Num()] * TrainTransform;
			++PointIndex;

			AMetropiaEnemyCharacterBase* Enemy = nullptr;
			if (EnemyPool)
			{
				Enemy = EnemyPool->Acquire(Spec.EnemyClass, SpawnTransform.GetLocation(), SpawnTransform.Rotator());
			}
			else
			{
				FActorSpawnParameters Parameters;
				Parameters.SpawnCollisionHandlingOverride =
					ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
				Enemy = World->SpawnActor<AMetropiaEnemyCharacterBase>(
					Spec.EnemyClass, SpawnTransform.GetLocation(), SpawnTransform.Rotator(), Parameters);
			}

			if (!IsValid(Enemy))
			{
				UE_LOG(LogTemp, Warning, TEXT("TrainAutoArrival %s: %s 소환에 실패했다."), *GetName(), *GetNameSafe(Spec.EnemyClass));
				continue;
			}

			if (!HoldPassenger(Enemy))
			{
				UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Enemy);
				continue;
			}

			FPassenger& Passenger = PassengerList.AddDefaulted_GetRef();
			Passenger.Enemy = Enemy;
			BindPassenger(Enemy);
		}
	}

	return PassengerList.Num();
}

bool AMetropiaTrainAutoArrivalActor::HoldPassenger(AMetropiaEnemyCharacterBase* Enemy)
{
	if (!IsValid(Enemy->GetController()))
	{
		Enemy->SpawnDefaultController();
	}

	// 풀에서 나온 적은 BT가 멈춰 있으므로 스포너와 같이 먼저 실행 상태로 만든 뒤 정지시킨다.
	AMetropiaEnemyAIControllerBase* AI = Cast<AMetropiaEnemyAIControllerBase>(Enemy->GetController());
	if (!IsValid(AI) || !AI->RunBehaviorTreeAsset() || !IsValid(AI->GetBlackboardComponent()))
	{
		return false;
	}

	// 빙의 시점에 이미 플레이어를 추격 대상으로 잡았을 수 있으므로 추격을 막고 대상과 상태를 되돌린다.
	Enemy->SetChaseBlocked(true);
	AI->GetBlackboardComponent()->ClearValue(AI->GetPlayerKeyName());
	Enemy->SetState(EEnemyState::Idle);

	AI->StopMovement();
	if (UBrainComponent* Brain = AI->GetBrainComponent())
	{
		Brain->PauseLogic(TrainPassengerLogicReason);
	}

	// 열차가 움직이는 동안 제자리에 서 있도록 열차 바닥에 태운다.
	if (UBoxComponent* Floor = TargetTrain->GetWalkableCollider())
	{
		Enemy->SetBase(Floor);
	}

	return true;
}

int32 AMetropiaTrainAutoArrivalActor::GetAlivePassengerCount() const
{
	int32 AliveCount = 0;
	for (const FPassenger& Passenger : PassengerList)
	{
		if (!Passenger.bGone && !IsPassengerGone(Passenger.Enemy.Get()))
		{
			++AliveCount;
		}
	}
	return AliveCount;
}

void AMetropiaTrainAutoArrivalActor::BindPassenger(AMetropiaEnemyCharacterBase* Enemy)
{
	Enemy->OnDead.AddUniqueDynamic(this, &ThisClass::OnPassengerDead);
	Enemy->OnDestroyed.AddUniqueDynamic(this, &ThisClass::OnPassengerDestroyed);
	Enemy->OnReleasedToPool.RemoveAll(this);
	Enemy->OnReleasedToPool.AddUObject(this, &ThisClass::OnPassengerReleased);
}

void AMetropiaTrainAutoArrivalActor::UnbindPassengers()
{
	for (const FPassenger& Passenger : PassengerList)
	{
		if (AMetropiaEnemyCharacterBase* Enemy = Passenger.Enemy.Get())
		{
			Enemy->OnDead.RemoveDynamic(this, &ThisClass::OnPassengerDead);
			Enemy->OnDestroyed.RemoveDynamic(this, &ThisClass::OnPassengerDestroyed);
			Enemy->OnReleasedToPool.RemoveAll(this);
		}
	}
}

void AMetropiaTrainAutoArrivalActor::MarkPassengerGone(AMetropiaEnemyCharacterBase* Enemy)
{
	for (FPassenger& Passenger : PassengerList)
	{
		if (Passenger.Enemy.Get() == Enemy)
		{
			Passenger.bGone = true;
			Passenger.bFinished = true;
		}
	}
}

void AMetropiaTrainAutoArrivalActor::CheckPassengersCleared()
{
	if (bPassengersClearedBroadcast || GetAlivePassengerCount() > ClearThreshold)
	{
		return;
	}

	bPassengersClearedBroadcast = true;
	OnPassengersCleared.Broadcast();
}

void AMetropiaTrainAutoArrivalActor::OnPassengerDead()
{
	// OnDead가 불릴 때는 이미 IsDead가 참이라 다시 세면 반영된다.
	CheckPassengersCleared();
}

void AMetropiaTrainAutoArrivalActor::OnPassengerDestroyed(AActor* DestroyedActor)
{
	// 파괴 중인 액터는 아직 유효할 수 있으므로 인자로 직접 빼 준다.
	AMetropiaEnemyCharacterBase* Enemy = Cast<AMetropiaEnemyCharacterBase>(DestroyedActor);
	MarkPassengerGone(Enemy);
	CheckPassengersCleared();
}

void AMetropiaTrainAutoArrivalActor::OnPassengerReleased(AMetropiaEnemyCharacterBase* Enemy)
{
	if (!IsValid(Enemy))
	{
		return;
	}

	// 풀로 들어간 몬스터는 다음 생에 이 액터의 알림을 다시 울리지 않도록 바인딩을 풀고 영구히 뺀다.
	Enemy->OnDead.RemoveDynamic(this, &ThisClass::OnPassengerDead);
	Enemy->OnDestroyed.RemoveDynamic(this, &ThisClass::OnPassengerDestroyed);
	MarkPassengerGone(Enemy);
	CheckPassengersCleared();
}

void AMetropiaTrainAutoArrivalActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	StepWalkers(DeltaTime);
}

void AMetropiaTrainAutoArrivalActor::LaunchPassenger(FPassenger& Passenger)
{
	AMetropiaEnemyCharacterBase* Enemy = Passenger.Enemy.Get();
	if (RouteSets.IsEmpty() || Passenger.bGone || IsPassengerGone(Enemy))
	{
		// 쓸 수 있는 하차 경로가 없으면 바로 BT를 재개한다. 이 경우 이동은 BT의 navmesh 추격이 맡는다.
		ReleasePassenger(Passenger);
		return;
	}

	// 자기 위치에서 수평 거리가 가장 가까운 문(경로의 첫 웨이포인트)을 고른다. 같으면 앞 번호가 이긴다.
	const FVector Start = Enemy->GetActorLocation();
	int32 BestRoute = 0;
	double BestDistanceSq = TNumericLimits<double>::Max();
	for (int32 RouteIndex = 0; RouteIndex < RouteSets.Num(); ++RouteIndex)
	{
		const double DistanceSq = FVector::DistSquared2D(Start, RouteSets[RouteIndex][0]);
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			BestRoute = RouteIndex;
		}
	}

	// 같은 문을 고른 몬스터끼리만 순서대로 -간격/0/+간격으로 벌린다.
	const int32 UseIndex = RouteUseCounts[BestRoute]++;

	Passenger.bWalking = true;
	Passenger.RouteIndex = BestRoute;
	Passenger.WaypointIndex = 0;
	Passenger.BestDistance = TNumericLimits<double>::Max();
	Passenger.StuckTime = 0.f;
	Passenger.WalkStart = Start;
	Passenger.SpreadOffset = static_cast<float>((UseIndex % 3) - 1) * RouteSpread;

	if (DisembarkWalkSpeed > 0.f)
	{
		Enemy->SetMaxSpeed(DisembarkWalkSpeed);
	}

	UE_LOG(LogTemp, Log, TEXT("TrainAutoArrival %s: %s 하차 경로 %d번(웨이포인트 %d개)으로 걷기 시작"), *GetName(), *GetNameSafe(Enemy), BestRoute, RouteSets[BestRoute].Num());
	SetActorTickEnabled(true);
}

void AMetropiaTrainAutoArrivalActor::StepWalkers(float DeltaTime)
{
	bool bAnyWalking = false;
	for (FPassenger& Passenger : PassengerList)
	{
		if (!Passenger.bWalking)
		{
			continue;
		}

		AMetropiaEnemyCharacterBase* Enemy = Passenger.Enemy.Get();
		const TArray<FVector>* Route = RouteSets.IsValidIndex(Passenger.RouteIndex) ? &RouteSets[Passenger.RouteIndex] : nullptr;
		if (Passenger.bGone || IsPassengerGone(Enemy) || !Route || !Route->IsValidIndex(Passenger.WaypointIndex))
		{
			Passenger.bWalking = false;
			Passenger.bFinished = true;
			continue;
		}

		// 목표 = 웨이포인트에서 진행 방향의 수직으로 몬스터마다 벌린 지점
		const FVector Previous = Passenger.WaypointIndex == 0 ? Passenger.WalkStart : (*Route)[Passenger.WaypointIndex - 1];
		const FVector Waypoint = (*Route)[Passenger.WaypointIndex];
		const FVector Forward = (Waypoint - Previous).GetSafeNormal2D();
		const FVector Right(Forward.Y, -Forward.X, 0.0);
		const FVector Target = Waypoint + Right * Passenger.SpreadOffset;

		FVector ToTarget = Target - Enemy->GetActorLocation();
		ToTarget.Z = 0.0;
		const double Distance = ToTarget.Size();

		bool bAdvance = Distance <= WaypointAcceptRadius;
		if (!bAdvance)
		{
			// 프레임마다 입력을 넣어야 캐릭터 이동 컴포넌트가 끊김 없이 걷는다. 회전은 이동 방향으로 부드럽게 돌린다.
			const FVector Direction = ToTarget / Distance;
			Enemy->AddMovementInput(Direction, 1.f);
			const FRotator TargetRotation(0.f, Direction.Rotation().Yaw, 0.f);
			Enemy->SetActorRotation(FMath::RInterpConstantTo(Enemy->GetActorRotation(), TargetRotation, DeltaTime, WalkTurnRate));

			if (Distance < Passenger.BestDistance - WalkProgressTolerance)
			{
				Passenger.BestDistance = Distance;
				Passenger.StuckTime = 0.f;
			}
			else
			{
				Passenger.StuckTime += DeltaTime;
			}

			if (WalkStuckTimeout > 0.f && Passenger.StuckTime >= WalkStuckTimeout)
			{
				UE_LOG(LogTemp, Warning, TEXT("TrainAutoArrival %s: %s가 웨이포인트 %d로 %.1f초 동안 나아가지 못해 건너뛴다."),
					*GetName(), *GetNameSafe(Enemy), Passenger.WaypointIndex, Passenger.StuckTime);
				bAdvance = true;
			}
		}

		if (bAdvance)
		{
			++Passenger.WaypointIndex;
			Passenger.BestDistance = TNumericLimits<double>::Max();
			Passenger.StuckTime = 0.f;
			if (Passenger.WaypointIndex >= Route->Num())
			{
				// 마지막 웨이포인트에 닿았다. 이제부터 BT의 추격이 맡는다.
				ReleasePassenger(Passenger);
				continue;
			}
		}

		bAnyWalking = true;
	}

	SetActorTickEnabled(bAnyWalking);
}

void AMetropiaTrainAutoArrivalActor::ReleasePassenger(FPassenger& Passenger)
{
	Passenger.bWalking = false;
	Passenger.bReleased = true;

	AMetropiaEnemyCharacterBase* Enemy = Passenger.Enemy.Get();
	AMetropiaEnemyAIControllerBase* AI = IsValid(Enemy) ? Cast<AMetropiaEnemyAIControllerBase>(Enemy->GetController()) : nullptr;
	if (Passenger.bGone || IsPassengerGone(Enemy) || !IsValid(AI))
	{
		Passenger.bFinished = true;
		return;
	}

	Enemy->SetChaseBlocked(false);

	// 이동은 BT의 추격이 맡는다. 스포너와 같은 순서로 플레이어를 추격 대상으로 지정한다.
	AMetropiaCharacter* Player = FindPlayerCharacter(GetWorld());
	if (IsValid(Player))
	{
		if (UBlackboardComponent* Blackboard = AI->GetBlackboardComponent())
		{
			Blackboard->SetValueAsObject(AI->GetPlayerKeyName(), Player);
			Blackboard->SetValueAsVector(TEXT("TargetPosition"), Player->GetActorLocation());
		}
		Enemy->SetState(EEnemyState::Chase);
	}
	else
	{
		// 플레이어가 나중에 생기면 컨트롤러의 재탐색이 추격을 시작하도록 재탐색을 걸어 둔다.
		UE_LOG(LogTemp, Warning, TEXT("TrainAutoArrival %s: 플레이어가 없어 %s를 추격시키지 못했다. BT만 재개하고 재탐색을 건다."),
			*GetName(), *GetNameSafe(Enemy));
		AI->ReevaluateSight();
	}

	if (UBrainComponent* Brain = AI->GetBrainComponent())
	{
		Brain->ResumeLogic(TrainPassengerLogicReason);
	}

	UE_LOG(LogTemp, Log, TEXT("TrainAutoArrival %s: %s 해제 (BT 재개, 플레이어 %s)"), *GetName(), *GetNameSafe(Enemy), IsValid(Player) ? TEXT("있음") : TEXT("없음"));
}

void AMetropiaTrainAutoArrivalActor::OnTrainArrived()
{
	if (Phase != EPhase::Riding)
	{
		return;
	}

	UnbindTrain();
	Phase = EPhase::Disembarking;

	// 도착 위치 기준으로 배치한 웨이포인트를 이 시점의 위치로 확정한다. 유효한 웨이포인트가 없는 경로는 건너뛴다.
	RouteSets.Reset();
	for (int32 RouteIndex = 0; RouteIndex < DisembarkRoutes.Num(); ++RouteIndex)
	{
		TArray<FVector> Locations;
		for (const TObjectPtr<AActor>& Waypoint : DisembarkRoutes[RouteIndex].Waypoints)
		{
			if (IsValid(Waypoint))
			{
				Locations.Add(Waypoint->GetActorLocation());
			}
		}

		if (Locations.IsEmpty())
		{
			UE_LOG(LogTemp, Warning, TEXT("TrainAutoArrival %s: DisembarkRoutes[%d]에 유효한 웨이포인트가 없어 건너뛴다."), *GetName(), RouteIndex);
			continue;
		}
		RouteSets.Add(MoveTemp(Locations));
	}
	RouteUseCounts.Init(0, RouteSets.Num());

	UE_LOG(LogTemp, Log, TEXT("TrainAutoArrival %s: 열차 도착. 몬스터 %d마리, 쓸 수 있는 하차 경로 %d개"), *GetName(), PassengerList.Num(), RouteSets.Num());
	if (RouteSets.IsEmpty() && !PassengerList.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("TrainAutoArrival %s: 쓸 수 있는 DisembarkRoutes가 없어 도착 후 바로 BT 추격으로 하차한다. navmesh가 열차 밖으로 이어져 있어야 한다."), *GetName());
	}

	OnTrainArrivedAtStation();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (DisembarkTimeout > 0.f)
	{
		World->GetTimerManager().SetTimer(TimeoutTimer, this, &ThisClass::OnDisembarkTimeout, DisembarkTimeout, false);
	}

	if (PassengerList.IsEmpty())
	{
		FinishDisembark();
		return;
	}

	if (DisembarkStartDelay <= 0.f)
	{
		BeginRelease();
		return;
	}

	World->GetTimerManager().SetTimer(StartDelayTimer, this, &ThisClass::BeginRelease, DisembarkStartDelay, false);
}

void AMetropiaTrainAutoArrivalActor::BeginRelease()
{
	UWorld* World = GetWorld();
	if (!World || Phase != EPhase::Disembarking)
	{
		return;
	}

	World->GetTimerManager().SetTimer(CheckTimer, this, &ThisClass::CheckDisembarked, DisembarkCheckInterval, true);
	ReleaseNextPassengers();
}

void AMetropiaTrainAutoArrivalActor::ReleaseNextPassengers()
{
	UWorld* World = GetWorld();
	if (!World || Phase != EPhase::Disembarking)
	{
		return;
	}

	// 간격이 0이면 한꺼번에 풀고, 아니면 한 마리씩 풀고 다음 차례를 예약한다.
	const bool bReleaseAll = ReleaseInterval <= 0.f;
	while (NextReleaseIndex < PassengerList.Num())
	{
		LaunchPassenger(PassengerList[NextReleaseIndex++]);
		if (!bReleaseAll)
		{
			break;
		}
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	if (NextReleaseIndex >= PassengerList.Num())
	{
		TimerManager.ClearTimer(ReleaseTimer);
	}
	else if (!TimerManager.IsTimerActive(ReleaseTimer))
	{
		TimerManager.SetTimer(ReleaseTimer, this, &ThisClass::ReleaseNextPassengers, ReleaseInterval, true);
	}
}

void AMetropiaTrainAutoArrivalActor::CheckDisembarked()
{
	if (Phase != EPhase::Disembarking)
	{
		return;
	}

	// 열차 안에 남은 몬스터 수. 아직 풀어 주지 않은 몬스터도 남은 것으로 센다.
	int32 RemainingCount = 0;
	for (FPassenger& Passenger : PassengerList)
	{
		if (Passenger.bFinished)
		{
			continue;
		}

		const AMetropiaEnemyCharacterBase* Enemy = Passenger.Enemy.Get();
		if (Passenger.bGone || IsPassengerGone(Enemy))
		{
			Passenger.bFinished = true;
			continue;
		}

		if (Passenger.bReleased && IsValid(TargetTrain) && !TargetTrain->IsLocationInsideTrain(Enemy->GetActorLocation()))
		{
			Passenger.bFinished = true;
			continue;
		}

		++RemainingCount;
	}

	if (RemainingCount == 0)
	{
		FinishDisembark();
	}
}

void AMetropiaTrainAutoArrivalActor::OnDisembarkTimeout()
{
	if (Phase != EPhase::Disembarking)
	{
		return;
	}

	int32 RemainingCount = 0;
	for (const FPassenger& Passenger : PassengerList)
	{
		RemainingCount += Passenger.bFinished ? 0 : 1;
	}
	UE_LOG(LogTemp, Warning, TEXT("TrainAutoArrival %s: 하차 대기 시간이 지나 %d마리가 열차 안에 남은 채 완료 처리한다."), *GetName(), RemainingCount);

	FinishDisembark();
}

void AMetropiaTrainAutoArrivalActor::FinishDisembark()
{
	if (Phase != EPhase::Disembarking)
	{
		return;
	}

	ClearTimers();
	Phase = EPhase::Done;

	// 시간 초과로 끝났을 때 아직 풀지 못했거나 하차 경로를 걷는 중인 몬스터가 멈춘 채 남지 않도록 지금 푼다.
	for (FPassenger& Passenger : PassengerList)
	{
		if (!Passenger.bReleased)
		{
			ReleasePassenger(Passenger);
		}
	}
	SetActorTickEnabled(false);

	OnDisembarkFinished.Broadcast();
}

void AMetropiaTrainAutoArrivalActor::UnbindTrain()
{
	if (IsValid(TargetTrain))
	{
		TargetTrain->OnTrainArrived.RemoveDynamic(this, &ThisClass::OnTrainArrived);
	}
}

void AMetropiaTrainAutoArrivalActor::ClearTimers()
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(StartDelayTimer);
		TimerManager.ClearTimer(ReleaseTimer);
		TimerManager.ClearTimer(CheckTimer);
		TimerManager.ClearTimer(TimeoutTimer);
	}
}
