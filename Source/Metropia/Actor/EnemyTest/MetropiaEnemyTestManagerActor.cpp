#include "MetropiaEnemyTestManagerActor.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Perception/AIPerceptionComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogMetropiaEnemyTest, Log, All);

AMetropiaEnemyTestManagerActor::AMetropiaEnemyTestManagerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	for (EMetropiaEnemyTestType Type : {
		EMetropiaEnemyTestType::Bat, EMetropiaEnemyTestType::Bee, EMetropiaEnemyTestType::Ghost,
		EMetropiaEnemyTestType::Mimic, EMetropiaEnemyTestType::Mushroom, EMetropiaEnemyTestType::Pumpkin,
		EMetropiaEnemyTestType::Spider, EMetropiaEnemyTestType::WildBoar, EMetropiaEnemyTestType::WildBoar_Bloom})
	{
		EnemyClasses.Add(Type);
	}
}

AMetropiaEnemyCharacterBase* AMetropiaEnemyTestManagerActor::SpawnAtPoint(TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass, ATargetPoint* SpawnPoint)
{
	if (!HasAuthority() || !GetWorld())
	{
		return nullptr;
	}
	if (!EnemyClass || EnemyClass->HasAnyClassFlags(CLASS_Abstract) || !IsValid(SpawnPoint))
	{
		UE_LOG(LogMetropiaEnemyTest, Warning, TEXT("Assign an enemy class and a valid TargetPoint on %s."), *GetName());
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	AMetropiaEnemyCharacterBase* Enemy = GetWorld()->SpawnActor<AMetropiaEnemyCharacterBase>(
		EnemyClass, SpawnPoint->GetActorLocation(), SpawnPoint->GetActorRotation(), SpawnParameters);
	if (!IsValid(Enemy))
	{
		UE_LOG(LogMetropiaEnemyTest, Warning, TEXT("Could not spawn %s at %s. Check the spawn point and collision."),
			*GetNameSafe(EnemyClass.Get()), *GetNameSafe(SpawnPoint));
		return nullptr;
	}
	return Enemy;
}

AMetropiaEnemyCharacterBase* AMetropiaEnemyTestManagerActor::SpawnEnemy(EMetropiaEnemyTestType EnemyType)
{
	const TSubclassOf<AMetropiaEnemyCharacterBase>* EnemyClass = EnemyClasses.Find(EnemyType);
	if (!EnemyClass || !*EnemyClass)
	{
		UE_LOG(LogMetropiaEnemyTest, Warning, TEXT("No class configured for enemy type %d."), static_cast<int32>(EnemyType));
		return nullptr;
	}
	AMetropiaEnemyCharacterBase* Enemy = SpawnAtPoint(*EnemyClass, EnemySpawnPoint);
	if (Enemy)
	{
		RegisterEnemy(Enemy);
	}
	return Enemy;
}

AMetropiaEnemyCharacterBase* AMetropiaEnemyTestManagerActor::RespawnDummy()
{
	if (!HasAuthority())
	{
		return nullptr;
	}
	// Validate settings before removing an existing dummy.
	if (!DummyEnemyClass || DummyEnemyClass->HasAnyClassFlags(CLASS_Abstract) || !IsValid(DummySpawnPoint))
	{
		UE_LOG(LogMetropiaEnemyTest, Warning, TEXT("Assign BP_DummyEnemy and DummySpawnPoint on %s."), *GetName());
		return nullptr;
	}
	if (DummyEnemy.IsValid() && !DummyEnemy->Destroy())
	{
		return nullptr;
	}
	AMetropiaEnemyCharacterBase* Enemy = SpawnAtPoint(DummyEnemyClass, DummySpawnPoint);
	if (!Enemy)
	{
		return nullptr;
	}
	DummyEnemy = Enemy;
	Enemy->SetInvulnerable(bDummyInvincible);
	// Keep the controller for combat/team state, but stop autonomous movement and attacks.
	if (AAIController* Controller = Cast<AAIController>(Enemy->GetController()))
	{
		Controller->StopMovement();
		Controller->ClearFocus(EAIFocusPriority::Gameplay);
		if (UBrainComponent* Brain = Controller->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Enemy test dummy"));
		}
		if (UAIPerceptionComponent* Perception = Controller->GetPerceptionComponent())
		{
			Perception->Deactivate();
		}
	}
	Enemy->GetCharacterMovement()->StopMovementImmediately();
	Enemy->GetCharacterMovement()->DisableMovement();
	RegisterEnemy(Enemy);
	return Enemy;
}

void AMetropiaEnemyTestManagerActor::SetDummyInvincible(bool bInvincible)
{
	if (!HasAuthority())
	{
		return;
	}
	bDummyInvincible = bInvincible;
	if (DummyEnemy.IsValid())
	{
		DummyEnemy->SetInvulnerable(bDummyInvincible);
	}
	OnTestStateChanged.Broadcast();
}

void AMetropiaEnemyTestManagerActor::RegisterEnemy(AMetropiaEnemyCharacterBase* Enemy)
{
	SpawnedEnemies.Add(Enemy);
	Enemy->OnDestroyed.AddUniqueDynamic(this, &ThisClass::HandleEnemyDestroyed);
	OnTestStateChanged.Broadcast();
}

void AMetropiaEnemyTestManagerActor::HandleEnemyDestroyed(AActor* DestroyedActor)
{
	SpawnedEnemies.RemoveAll([DestroyedActor](const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy)
	{
		return !Enemy.IsValid() || Enemy.Get() == DestroyedActor;
	});
	if (!DummyEnemy.IsValid() || DummyEnemy.Get() == DestroyedActor)
	{
		DummyEnemy.Reset();
	}
	OnTestStateChanged.Broadcast();
}

int32 AMetropiaEnemyTestManagerActor::GetSpawnedEnemyCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : SpawnedEnemies)
	{
		if (Enemy.IsValid())
		{
			++Count;
		}
	}
	return Count;
}

void AMetropiaEnemyTestManagerActor::RemoveAllEnemies()
{
	if (!HasAuthority())
	{
		return;
	}
	// Destroy callbacks modify SpawnedEnemies, so iterate a snapshot.
	const TArray<TWeakObjectPtr<AMetropiaEnemyCharacterBase>> EnemiesToRemove = SpawnedEnemies;
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : EnemiesToRemove)
	{
		if (Enemy.IsValid())
		{
			Enemy->Destroy();
		}
	}
	SpawnedEnemies.RemoveAll([](const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy) { return !Enemy.IsValid(); });
	OnTestStateChanged.Broadcast();
}

void AMetropiaEnemyTestManagerActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const TWeakObjectPtr<AMetropiaEnemyCharacterBase>& Enemy : SpawnedEnemies)
	{
		if (Enemy.IsValid())
		{
			Enemy->OnDestroyed.RemoveDynamic(this, &ThisClass::HandleEnemyDestroyed);
		}
	}
	SpawnedEnemies.Reset();
	DummyEnemy.Reset();
	Super::EndPlay(EndPlayReason);
}
