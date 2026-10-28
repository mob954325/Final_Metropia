#include "MetropiaEnemySpawnerActor.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/TargetPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Enemy/MetropiaEnemyMimicChest.h"
#include "Metropia/Enemy/MetropiaEnemyPoolSubsystem.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "TimerManager.h"

AMetropiaEnemySpawnerActor::AMetropiaEnemySpawnerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	SpawnVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnVolume"));
	SpawnVolume->SetupAttachment(SceneRoot);
	SpawnVolume->SetBoxExtent(FVector(300.f, 300.f, 100.f));
	SpawnVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(300.f, 300.f, 150.f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AMetropiaEnemySpawnerActor::KillAll()
{
	if (!HasAuthority() || bSpawnerDisabled)
	{
		return;
	}

	// Inactive는 ActivateSpawner()에서 다시 활성화할 수 있으므로 사용하지 않는다.
	bSpawnerDisabled = true;
	State = EMetropiaSpawnerState::Cleared;

	// 강제 정리에서는 전멸 및 클리어 이벤트를 발생시키지 않는다.
	bAllDeadBroadcast = true;

	GetWorldTimerManager().ClearTimer(BurstTimer);
	GetWorldTimerManager().ClearTimer(NextWaveTimer);
	ScheduledCount = 0;

	if (IsValid(TriggerBox))
	{
		TriggerBox->OnComponentBeginOverlap.RemoveDynamic(this, &ThisClass::OnTriggerOverlap);
		TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// 파괴 콜백에서 원본 컨테이너가 변경되지 않도록 복사 후 비운다.
	const TSet<TWeakObjectPtr<AMetropiaEnemyCharacterBase>> EnemiesToDestroy = LiveEnemies;
	LiveEnemies.Reset();
	AliveCount = 0;

	// 하나라도 파괴하기 전에 모든 적에서 이 스포너의 콜백을 해제한다.
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : EnemiesToDestroy)
	{
		if (Enemy.IsValid())
		{
			Enemy->OnDead.RemoveDynamic(this, &ThisClass::OnEnemyDead);
			Enemy->OnDestroyed.RemoveDynamic(this, &ThisClass::OnEnemyDestroyed);
			Enemy->OnReleasedToPool.RemoveAll(this);
		}
	}

	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : EnemiesToDestroy)
	{
		if (Enemy.IsValid())
		{
			UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Enemy.Get());
		}
	}
}

void AMetropiaEnemySpawnerActor::ScheduleBurst(float Delay)
{
	if (bSpawnerDisabled || State != EMetropiaSpawnerState::Active ||
		SpawnedCount >= PlannedCount || GetCapacity() == 0 ||
		bBurstInProgress || GetWorldTimerManager().IsTimerActive(BurstTimer))
	{
		return;
	}

	ScheduledCount = FMath::Min3(PlannedCount - SpawnedCount, SpawnPerBurst, GetCapacity());

	FVector Location = SpawnArea == EMetropiaSpawnArea::Volume && IsValid(SpawnVolume)
		? SpawnVolume->GetComponentLocation() : GetActorLocation();

	if (SpawnArea == EMetropiaSpawnArea::Points && !SpawnPoints.IsEmpty())
	{
		for (int32 Offset = 0; Offset < SpawnPoints.Num(); ++Offset)
		{
			ATargetPoint* Point = SpawnPoints[(NextPointIndex + Offset) % SpawnPoints.Num()];
			if (IsValid(Point))
			{
				Location = Point->GetActorLocation();
				break;
			}
		}
	}

	OnBurstScheduled.Broadcast(Location, Delay, ScheduledCount);

	// 예약 알림을 받은 쪽에서 KillAll()을 호출했을 수 있다.
	if (bSpawnerDisabled || State != EMetropiaSpawnerState::Active)
	{
		return;
	}

	GetWorldTimerManager().SetTimer(BurstTimer, this, &ThisClass::SpawnBurst,
		FMath::Max(Delay, KINDA_SMALL_NUMBER), false);
}

void AMetropiaEnemySpawnerActor::SpawnBurst()
{
	if (!HasAuthority() || bSpawnerDisabled || State != EMetropiaSpawnerState::Active)
	{
		return;
	}

	if (!IsValid(TargetPlayer))
	{
		Fail(TEXT("TargetPlayerLost"));
		return;
	}

	GetWorldTimerManager().ClearTimer(BurstTimer);
	bBurstInProgress = true;

	const int32 Count = FMath::Min3(PlannedCount - SpawnedCount, ScheduledCount, GetCapacity());
	ScheduledCount = 0;

	int32 Succeeded = 0;

	// OnEnemySpawned 등에서 KillAll()이 호출되면 남은 스폰을 중단한다.
	for (int32 Attempt = 0; Attempt < Count && !bSpawnerDisabled; ++Attempt)
	{
		const TSubclassOf<AMetropiaEnemyCharacterBase> Class = SelectEnemyClass();
		FVector Location;

		if (!Class || !SelectSpawnLocation(Location))
		{
			continue;
		}

		// 쉬고 있는 적이 있으면 되살려 쓰고, 없으면 SpawnActor한다. ( 261022 )
		AMetropiaEnemyCharacterBase* Enemy = nullptr;
		if (UMetropiaEnemyPoolSubsystem* EnemyPool = GetWorld()->GetSubsystem<UMetropiaEnemyPoolSubsystem>())
		{
			Enemy = EnemyPool->Acquire(Class, Location, FRotator::ZeroRotator);
		}
		else
		{
			FActorSpawnParameters Parameters;
			Parameters.SpawnCollisionHandlingOverride =
				ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
			Enemy = GetWorld()->SpawnActor<AMetropiaEnemyCharacterBase>(
				Class, Location, FRotator::ZeroRotator, Parameters);
		}

		if (!IsValid(Enemy))
		{
			continue;
		}

		// SpawnActor 내부 초기화 중 종료되면 아직 등록되지 않은 적도 제거한다.
		if (bSpawnerDisabled)
		{
			UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Enemy);
			break;
		}

		Enemy->SetChaseBlocked(false);

		if (!IsValid(Enemy->GetController()))
		{
			Enemy->SpawnDefaultController();
		}

		AMetropiaEnemyAIControllerBase* AI = Cast<AMetropiaEnemyAIControllerBase>(
			Enemy->GetController());

		if (!IsValid(AI) || !AI->RunBehaviorTreeAsset() || !IsValid(AI->GetBlackboardComponent()))
		{
			UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Enemy);
			continue;
		}

		if (AMetropiaEnemyMimicChest* Mimic = Cast<AMetropiaEnemyMimicChest>(Enemy))
		{
			Mimic->Wake();
			if (!Mimic->IsWake())
			{
				UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Enemy);
				continue;
			}
		}

		UBlackboardComponent* Blackboard = AI->GetBlackboardComponent();
		Blackboard->SetValueAsObject(AI->GetPlayerKeyName(), TargetPlayer);
		Blackboard->SetValueAsVector(TEXT("TargetPosition"), TargetPlayer->GetActorLocation());

		Enemy->SetState(EEnemyState::Chase);
		if (Enemy->GetState() != EEnemyState::Chase)
		{
			UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Enemy);
			continue;
		}

		// AI 초기화나 상태 변경 중 KillAll()이 호출된 경우를 처리한다.
		if (bSpawnerDisabled)
		{
			UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Enemy);
			break;
		}

		LiveEnemies.Add(Enemy);

		if (ClassSelection == EMetropiaSpawnClassSelection::All)
		{
			--AllEnemyRemainingCounts[NextEnemyClassIndex];
			NextEnemyClassIndex = (NextEnemyClassIndex + 1) % AllEnemyClasses.Num();
		}

		++SpawnedCount;
		++AliveCount;
		++Succeeded;

		Enemy->OnDead.AddUniqueDynamic(this, &ThisClass::OnEnemyDead);
		Enemy->OnDestroyed.AddUniqueDynamic(this, &ThisClass::OnEnemyDestroyed);
		Enemy->OnReleasedToPool.RemoveAll(this);
		Enemy->OnReleasedToPool.AddUObject(this, &ThisClass::OnEnemyReleased);
		OnEnemySpawned.Broadcast(Enemy);
	}

	bBurstInProgress = false;

	// 강제 종료 후 실패 처리, 클리어 판정, 추가 예약을 하지 않는다.
	if (bSpawnerDisabled)
	{
		return;
	}

	FailedBurstCount = Succeeded > 0 ? 0 : FailedBurstCount + 1;

	if (FailedBurstCount >= 3 && SpawnedCount < PlannedCount)
	{
		Fail(TEXT("SpawnAttemptsFailed"));
		return;
	}

	CheckCompletion();

	if (State == EMetropiaSpawnerState::Active && GetCapacity() > 0)
	{
		ScheduleBurst(SpawnInterval);
	}
}

bool AMetropiaEnemySpawnerActor::AreAllPlannedEnemiesDead() const
{
	// 강제 정리와 미시작 상태는 정상적인 전멸 완료로 취급하지 않는다.
	return !bSpawnerDisabled &&
		(State == EMetropiaSpawnerState::Active || State == EMetropiaSpawnerState::Cleared) &&
		SpawnedCount == PlannedCount && AliveCount == 0 && bAllDeadBroadcast;
}

void AMetropiaEnemySpawnerActor::CheckCompletion()
{
	if (bSpawnerDisabled || SpawnedCount != PlannedCount)
	{
		return;
	}

	if (AliveCount == 0 && !bAllDeadBroadcast)
	{
		bAllDeadBroadcast = true;
		OnAllSpawnedEnemyDead.Broadcast();

		// 전멸 이벤트 처리 중 KillAll()이 호출된 경우 중단한다.
		if (bSpawnerDisabled)
		{
			return;
		}
	}

	if (State != EMetropiaSpawnerState::Active || AliveCount > ClearThreshold)
	{
		return;
	}

	State = EMetropiaSpawnerState::Cleared;
	GetWorldTimerManager().ClearTimer(BurstTimer);
	OnWaveCleared.Broadcast();

	// 웨이브 완료 이벤트 처리 중 종료되면 다음 웨이브를 예약하지 않는다.
	if (bSpawnerDisabled)
	{
		return;
	}

	if (IsValid(NextSpawner))
	{
		GetWorldTimerManager().SetTimer(NextWaveTimer, this, &ThisClass::ActivateNextSpawner,
			FMath::Max(NextWaveDelay, KINDA_SMALL_NUMBER), false);
	}
	else
	{
		OnEncounterCleared.Broadcast();
	}
}

void AMetropiaEnemySpawnerActor::ActivateNextSpawner()
{
	if (!HasAuthority() || bSpawnerDisabled)
	{
		return;
	}

	if (IsValid(NextSpawner))
	{
		NextSpawner->ActivateSpawner(TargetPlayer);
	}
}

void AMetropiaEnemySpawnerActor::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority() || Trigger != EMetropiaSpawnerTrigger::PlayerOverlap)
	{
		return;
	}

	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnTriggerOverlap);
	TArray<AActor*> OverlappingActors;
	TriggerBox->GetOverlappingActors(OverlappingActors, AMetropiaCharacter::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(Actor))
		{
			ActivateSpawner(Player);
			break;
		}
	}
}

void AMetropiaEnemySpawnerActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(BurstTimer);
	GetWorldTimerManager().ClearTimer(NextWaveTimer);
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : LiveEnemies)
	{
		if (Enemy.IsValid())
		{
			Enemy->OnDead.RemoveDynamic(this, &ThisClass::OnEnemyDead);
			Enemy->OnDestroyed.RemoveDynamic(this, &ThisClass::OnEnemyDestroyed);
			Enemy->OnReleasedToPool.RemoveAll(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AMetropiaEnemySpawnerActor::SpawnEnemy()
{
	ActivateSpawner();
}

void AMetropiaEnemySpawnerActor::ActivateSpawner(AMetropiaCharacter* InTargetPlayer)
{
	if (!HasAuthority() || State != EMetropiaSpawnerState::Inactive)
	{
		return;
	}

	if (IsValid(InTargetPlayer))
	{
		TargetPlayer = InTargetPlayer;
	}
	if (!IsValid(TargetPlayer))
	{
		TargetPlayer = Cast<AMetropiaCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	}
	if (!IsValid(TargetPlayer))
	{
		Fail(TEXT("MissingTargetPlayer"));
		return;
	}

	// 단순 트리거이면 Active상태로 둔다. (261006 : 이성호)
	if (bIsOnlyTrigger)
	{
		State = EMetropiaSpawnerState::Active; // 바로 종료될 것을 예상.
		CheckCompletion();
		return;
	}
	
	PlannedCount = TotalSpawnCount > 0 ? TotalSpawnCount : SpawnPoints.Num();
	
	if (ClassSelection == EMetropiaSpawnClassSelection::All)
	{
		AllEnemyClasses.Reset();
		AllEnemyRemainingCounts.Reset();
		NextEnemyClassIndex = 0;
		int64 AllSpawnCount = 0;
		for (int32 Index = 0; Index < EnemyClasses.Num(); ++Index)
		{
			const TSubclassOf<AMetropiaEnemyCharacterBase> Candidate = EnemyClasses[Index];
			if (Candidate)
			{
				const int32 Count = EnemySpawnCounts.IsValidIndex(Index) ? EnemySpawnCounts[Index] : SpawnCountPerClass;
				if (Count < 0)
				{
					Fail(TEXT("InvalidSpawnSettings"));
					return;
				}
				AllEnemyClasses.Add(Candidate);
				AllEnemyRemainingCounts.Add(Count);
				AllSpawnCount += Count;
			}
		}
		if (EnemyClasses.IsEmpty() && EnemyClass)
		{
			const int32 Count = EnemySpawnCounts.IsValidIndex(0) ? EnemySpawnCounts[0] : SpawnCountPerClass;
			if (Count < 0)
			{
				Fail(TEXT("InvalidSpawnSettings"));
				return;
			}
			AllEnemyClasses.Add(EnemyClass);
			AllEnemyRemainingCounts.Add(Count);
			AllSpawnCount = Count;
		}
		if (AllEnemyClasses.IsEmpty())
		{
			Fail(TEXT("MissingEnemyClass"));
			return;
		}
		if (AllSpawnCount > MAX_int32)
		{
			Fail(TEXT("InvalidSpawnSettings"));
			return;
		}
		PlannedCount = static_cast<int32>(AllSpawnCount);
	}
	if (PlannedCount <= 0 || SpawnPerBurst <= 0 || MaxAliveCount < 0 || ClearThreshold < 0 ||
		SpawnInterval < 0.f || FirstBurstDelay < 0.f || NextWaveDelay < 0.f)
	{
		Fail(TEXT("InvalidSpawnSettings"));
		return;
	}
	if (SpawnArea == EMetropiaSpawnArea::Points && SpawnPoints.IsEmpty())
	{
		Fail(TEXT("MissingSpawnPoints"));
		return;
	}
	if (!SelectEnemyClass())
	{
		Fail(TEXT("MissingEnemyClass"));
		return;
	}

	State = EMetropiaSpawnerState::Active;
	ScheduleBurst(FirstBurstDelay);
}

void AMetropiaEnemySpawnerActor::OnTriggerOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(OtherActor))
	{
		ActivateSpawner(Player);
		CheckCompletion(); // 트리거로만 활용될 수 있으므로 확인 함수 호출 (261006: 이성호)
	}
}

TSubclassOf<AMetropiaEnemyCharacterBase> AMetropiaEnemySpawnerActor::SelectEnemyClass()
{
	if (ClassSelection == EMetropiaSpawnClassSelection::All)
	{
		// 소환 개수가 남은 항목을 순환하며, 실패한 항목은 재시도할 때 같은 순서를 유지한다.
		for (int32 Offset = 0; Offset < AllEnemyClasses.Num(); ++Offset)
		{
			const int32 Index = (NextEnemyClassIndex + Offset) % AllEnemyClasses.Num();
			if (AllEnemyRemainingCounts[Index] > 0)
			{
				NextEnemyClassIndex = Index;
				return AllEnemyClasses[Index];
			}
		}
		return nullptr;
	}
	if (EnemyClasses.IsEmpty())
	{
		return EnemyClass;
	}
	if (ClassSelection == EMetropiaSpawnClassSelection::Single)
	{
		return EnemyClasses.IsValidIndex(SingleClassIndex) ? EnemyClasses[SingleClassIndex] : nullptr;
	}

	TArray<TSubclassOf<AMetropiaEnemyCharacterBase>> ValidClasses;
	for (const TSubclassOf<AMetropiaEnemyCharacterBase>& Candidate : EnemyClasses)
	{
		if (Candidate)
		{
			ValidClasses.Add(Candidate);
		}
	}
	return ValidClasses.IsEmpty() ? nullptr : ValidClasses[FMath::RandHelper(ValidClasses.Num())];
}

bool AMetropiaEnemySpawnerActor::SelectSpawnLocation(FVector& OutLocation)
{
	if (SpawnArea == EMetropiaSpawnArea::Volume)
	{
		if (!IsValid(SpawnVolume))
		{
			return false;
		}
		const FVector Extent = SpawnVolume->GetUnscaledBoxExtent();
		const FVector LocalPoint(FMath::FRandRange(-Extent.X, Extent.X),
			FMath::FRandRange(-Extent.Y, Extent.Y), -Extent.Z);
		OutLocation = SpawnVolume->GetComponentTransform().TransformPosition(LocalPoint);
		return true;
	}

	for (int32 Attempt = 0; Attempt < SpawnPoints.Num(); ++Attempt)
	{
		const int32 Index = NextPointIndex++ % SpawnPoints.Num();
		if (IsValid(SpawnPoints[Index]))
		{
			OutLocation = SpawnPoints[Index]->GetActorLocation();
			return true;
		}
	}
	return false;
}

int32 AMetropiaEnemySpawnerActor::GetCapacity() const
{
	return MaxAliveCount == 0 ? MAX_int32 : FMath::Max(0, MaxAliveCount - AliveCount);
}

void AMetropiaEnemySpawnerActor::ReconcileEnemies()
{
	TArray<TWeakObjectPtr<AMetropiaEnemyCharacterBase>> Finished;
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : LiveEnemies)
	{
		if (!Enemy.IsValid() || IMetropiaCombatInterface::Execute_IsDead(Enemy.Get()))
		{
			Finished.Add(Enemy);
		}
	}
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : Finished)
	{
		if (Enemy.IsValid())
		{
			Enemy->OnDead.RemoveDynamic(this, &ThisClass::OnEnemyDead);
			Enemy->OnDestroyed.RemoveDynamic(this, &ThisClass::OnEnemyDestroyed);
			Enemy->OnReleasedToPool.RemoveAll(this);
		}
		LiveEnemies.Remove(Enemy);
		--AliveCount;
	}
}

void AMetropiaEnemySpawnerActor::OnEnemyDead()
{
	if (!HasAuthority())
	{
		return;
	}
	ReconcileEnemies();
	CheckCompletion();
	if (State == EMetropiaSpawnerState::Active)
	{
		ScheduleBurst(SpawnInterval);
	}
}

void AMetropiaEnemySpawnerActor::OnEnemyDestroyed(AActor* DestroyedActor)
{
	AMetropiaEnemyCharacterBase* Enemy = Cast<AMetropiaEnemyCharacterBase>(DestroyedActor);
	if (!HasAuthority() || !Enemy || LiveEnemies.Remove(Enemy) == 0)
	{
		return;
	}
	--AliveCount;
	CheckCompletion();
	if (State == EMetropiaSpawnerState::Active)
	{
		ScheduleBurst(SpawnInterval);
	}
}

void AMetropiaEnemySpawnerActor::OnEnemyReleased(AMetropiaEnemyCharacterBase* Enemy)
{
	if (!IsValid(Enemy))
	{
		return;
	}

	// 풀로 들어간 적이 다음 생에 이 스포너의 사망 알림을 다시 울리지 않도록 바인딩을 모두 푼다.
	Enemy->OnDead.RemoveDynamic(this, &ThisClass::OnEnemyDead);
	Enemy->OnDestroyed.RemoveDynamic(this, &ThisClass::OnEnemyDestroyed);
	OnEnemyDestroyed(Enemy);
}

void AMetropiaEnemySpawnerActor::Fail(FName Reason)
{
	State = EMetropiaSpawnerState::Failed;
	GetWorldTimerManager().ClearTimer(BurstTimer);
	GetWorldTimerManager().ClearTimer(NextWaveTimer);
	UE_LOG(LogTemp, Error, TEXT("Enemy spawner %s failed: %s"), *GetName(), *Reason.ToString());
	OnSpawnFailed.Broadcast(Reason);
}
