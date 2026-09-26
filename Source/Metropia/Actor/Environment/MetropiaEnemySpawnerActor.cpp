#include "MetropiaEnemySpawnerActor.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/TargetPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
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

	PlannedCount = TotalSpawnCount > 0 ? TotalSpawnCount : SpawnPoints.Num();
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
	}
}

TSubclassOf<AMetropiaEnemyCharacterBase> AMetropiaEnemySpawnerActor::SelectEnemyClass() const
{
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

void AMetropiaEnemySpawnerActor::ScheduleBurst(float Delay)
{
	if (State != EMetropiaSpawnerState::Active || SpawnedCount >= PlannedCount || GetCapacity() == 0 ||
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
	GetWorldTimerManager().SetTimer(BurstTimer, this, &ThisClass::SpawnBurst,
		FMath::Max(Delay, KINDA_SMALL_NUMBER), false);
}

void AMetropiaEnemySpawnerActor::SpawnBurst()
{
	if (!HasAuthority() || State != EMetropiaSpawnerState::Active)
	{
		return;
	}
	if (!IsValid(TargetPlayer))
	{
		Fail(TEXT("TargetPlayerLost"));
		return;
	}
	// A one-shot timer is still marked Executing inside its callback.
	GetWorldTimerManager().ClearTimer(BurstTimer);
	bBurstInProgress = true;

	const int32 Count = FMath::Min3(PlannedCount - SpawnedCount, ScheduledCount, GetCapacity());
	ScheduledCount = 0;
	int32 Succeeded = 0;
	for (int32 Attempt = 0; Attempt < Count; ++Attempt)
	{
		const TSubclassOf<AMetropiaEnemyCharacterBase> Class = SelectEnemyClass();
		FVector Location;
		if (!Class || !SelectSpawnLocation(Location))
		{
			continue;
		}

		FActorSpawnParameters Parameters;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
		AMetropiaEnemyCharacterBase* Enemy = GetWorld()->SpawnActor<AMetropiaEnemyCharacterBase>(
			Class, Location, FRotator::ZeroRotator, Parameters);
		if (!IsValid(Enemy))
		{
			continue;
		}

		if (!IsValid(Enemy->GetController()))
		{
			Enemy->SpawnDefaultController();
		}
		AMetropiaEnemyAIControllerBase* AI = Cast<AMetropiaEnemyAIControllerBase>(Enemy->GetController());
		if (!IsValid(AI) || !AI->RunBehaviorTreeAsset() || !IsValid(AI->GetBlackboardComponent()))
		{
			Enemy->Destroy();
			continue;
		}

		UBlackboardComponent* Blackboard = AI->GetBlackboardComponent();
		Blackboard->SetValueAsObject(AI->GetPlayerKeyName(), TargetPlayer);
		Blackboard->SetValueAsVector(TEXT("TargetPosition"), TargetPlayer->GetActorLocation());
		Enemy->SetState(EEnemyState::Chase);
		if (Enemy->GetState() != EEnemyState::Chase)
		{
			Enemy->Destroy();
			continue;
		}

		LiveEnemies.Add(Enemy);
		++SpawnedCount;
		++AliveCount;
		++Succeeded;
		Enemy->OnDead.AddUniqueDynamic(this, &ThisClass::OnEnemyDead);
		Enemy->OnDestroyed.AddUniqueDynamic(this, &ThisClass::OnEnemyDestroyed);
		OnEnemySpawned.Broadcast(Enemy);
	}

	FailedBurstCount = Succeeded > 0 ? 0 : FailedBurstCount + 1;
	bBurstInProgress = false;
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

void AMetropiaEnemySpawnerActor::CheckCompletion()
{
	if (SpawnedCount != PlannedCount)
	{
		return;
	}
	if (AliveCount == 0 && !bAllDeadBroadcast)
	{
		bAllDeadBroadcast = true;
		OnAllSpawnedEnemyDead.Broadcast();
	}
	if (State != EMetropiaSpawnerState::Active || AliveCount > ClearThreshold)
	{
		return;
	}

	State = EMetropiaSpawnerState::Cleared;
	GetWorldTimerManager().ClearTimer(BurstTimer);
	OnWaveCleared.Broadcast();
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
	if (IsValid(NextSpawner))
	{
		NextSpawner->ActivateSpawner(TargetPlayer);
	}
}

void AMetropiaEnemySpawnerActor::Fail(FName Reason)
{
	State = EMetropiaSpawnerState::Failed;
	GetWorldTimerManager().ClearTimer(BurstTimer);
	GetWorldTimerManager().ClearTimer(NextWaveTimer);
	UE_LOG(LogTemp, Error, TEXT("Enemy spawner %s failed: %s"), *GetName(), *Reason.ToString());
	OnSpawnFailed.Broadcast(Reason);
}
