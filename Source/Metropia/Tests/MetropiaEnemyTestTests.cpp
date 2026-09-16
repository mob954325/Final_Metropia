#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "GameplayEffect.h"
#include "Metropia/Actor/EnemyTest/MetropiaEnemyTestManagerActor.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "UObject/Script.h"

namespace MetropiaEnemyTestTests
{
struct FScopedWorld
{
	// The fixture has no running level; allow reflected combat/destroy callbacks.
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);

	FScopedWorld()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	}

	~FScopedWorld()
	{
		if (World)
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyTestInvulnerabilityTest,
	"Metropia.EnemyTest.InvulnerabilityDiscardsIncomingDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyTestInvulnerabilityTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyTestTests::FScopedWorld TestWorld;
	AMetropiaEnemyCharacterBase* Enemy = TestWorld.World->SpawnActor<AMetropiaEnemyCharacterBase>();
	if (!TestNotNull(TEXT("Enemy spawned"), Enemy))
	{
		return false;
	}

	UAbilitySystemComponent* ASC = Enemy->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(Enemy, Enemy);
	ASC->AddAttributeSetSubobject(FindObjectChecked<UMetropiaAttributeSet>(Enemy, TEXT("AttributeSet")));
	ASC->SetNumericAttributeBase(UMetropiaAttributeSet::GetMaxHealthAttribute(), 100.f);
	ASC->SetNumericAttributeBase(UMetropiaAttributeSet::GetHealthAttribute(), 100.f);

	UGameplayEffect* DamageEffect = NewObject<UGameplayEffect>();
	DamageEffect->DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo& Damage = DamageEffect->Modifiers.AddDefaulted_GetRef();
	Damage.Attribute = UMetropiaAttributeSet::GetIncomingDamageAttribute();
	Damage.ModifierOp = EGameplayModOp::Additive;
	Damage.ModifierMagnitude = FScalableFloat(10.f);

	Enemy->SetInvulnerable(true);
	ASC->ApplyGameplayEffectToSelf(DamageEffect, 1.f, ASC->MakeEffectContext());
	ASC->ApplyGameplayEffectToSelf(DamageEffect, 1.f, ASC->MakeEffectContext());
	TestEqual(TEXT("Invulnerable hits preserve health"),
		ASC->GetNumericAttribute(UMetropiaAttributeSet::GetHealthAttribute()), 100.f);
	TestEqual(TEXT("Ignored hits must not accumulate for the next vulnerable hit"),
		ASC->GetNumericAttribute(UMetropiaAttributeSet::GetIncomingDamageAttribute()), 0.f);

	Enemy->SetInvulnerable(false);
	ASC->ApplyGameplayEffectToSelf(DamageEffect, 1.f, ASC->MakeEffectContext());
	TestEqual(TEXT("Only the new hit deals damage after invulnerability is disabled"),
		ASC->GetNumericAttribute(UMetropiaAttributeSet::GetHealthAttribute()), 90.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyTestSpawnLifecycleTest,
	"Metropia.EnemyTest.SpawnLifecycleAndRemovalScope",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyTestSpawnLifecycleTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyTestTests::FScopedWorld TestWorld;
	AMetropiaEnemyTestManagerActor* Manager = TestWorld.World->SpawnActor<AMetropiaEnemyTestManagerActor>();
	AMetropiaEnemyCharacterBase* PlacedEnemy = TestWorld.World->SpawnActor<AMetropiaEnemyCharacterBase>();
	ATargetPoint* SpawnPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	SpawnPoint->SetActorLocation(FVector(1000.f, 0.f, 100.f));
	Manager->EnemySpawnPoint = SpawnPoint;
	Manager->DummySpawnPoint = SpawnPoint;
	Manager->DummyEnemyClass = AMetropiaEnemyCharacterBase::StaticClass();
	Manager->EnemyClasses.Add(EMetropiaEnemyTestType::Ghost, AMetropiaEnemyCharacterBase::StaticClass());

	AMetropiaEnemyCharacterBase* Enemy = Manager->SpawnEnemy(EMetropiaEnemyTestType::Ghost);
	if (!TestNotNull(TEXT("Configured enemy spawns"), Enemy))
	{
		return false;
	}
	TestTrue(TEXT("Enemy uses the assigned spawn point"), Enemy->GetActorLocation().Equals(SpawnPoint->GetActorLocation()));
	TestEqual(TEXT("Pre-placed enemies are excluded from the count"), Manager->GetSpawnedEnemyCount(), 1);
	Enemy->Destroy();
	TestEqual(TEXT("External destruction updates the count"), Manager->GetSpawnedEnemyCount(), 0);

	Manager->SetDummyInvincible(false);
	AMetropiaEnemyCharacterBase* FirstDummy = Manager->RespawnDummy();
	if (!TestNotNull(TEXT("Dummy spawns"), FirstDummy))
	{
		return false;
	}
	TestFalse(TEXT("Dummy uses the saved invulnerability setting"),
		IMetropiaCombatInterface::Execute_IsInvulnerable(FirstDummy));
	Manager->SetDummyInvincible(true);
	TestTrue(TEXT("Checkbox changes the existing dummy immediately"),
		IMetropiaCombatInterface::Execute_IsInvulnerable(FirstDummy));
	AMetropiaEnemyCharacterBase* SecondDummy = Manager->RespawnDummy();
	if (!TestNotNull(TEXT("Dummy respawns"), SecondDummy))
	{
		return false;
	}
	TestFalse(TEXT("Respawn destroys the previous dummy"), IsValid(FirstDummy));
	TestTrue(TEXT("Respawn preserves invulnerability"), IMetropiaCombatInterface::Execute_IsInvulnerable(SecondDummy));
	TestEqual(TEXT("Respawn maintains exactly one dummy"), Manager->GetSpawnedEnemyCount(), 1);

	SpawnPoint->SetActorLocation(FVector(2000.f, 0.f, 100.f));
	AMetropiaEnemyCharacterBase* SecondEnemy = Manager->SpawnEnemy(EMetropiaEnemyTestType::Ghost);
	if (!TestNotNull(TEXT("Another enemy spawns alongside the dummy"), SecondEnemy))
	{
		return false;
	}
	TestEqual(TEXT("Count includes the spawned enemy and dummy"), Manager->GetSpawnedEnemyCount(), 2);
	Manager->RemoveAllEnemies();
	TestFalse(TEXT("Remove All destroys the spawned enemy"), IsValid(SecondEnemy));
	TestFalse(TEXT("Remove All destroys the spawned dummy"), IsValid(SecondDummy));
	TestTrue(TEXT("Remove All preserves the pre-placed enemy"), IsValid(PlacedEnemy));
	TestEqual(TEXT("Remove All resets the count"), Manager->GetSpawnedEnemyCount(), 0);
	Manager->RemoveAllEnemies();
	TestEqual(TEXT("Repeated removal is safe"), Manager->GetSpawnedEnemyCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyTestMissingSettingsTest,
	"Metropia.EnemyTest.MissingSettingsDoNotChangeSpawnedEnemies",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyTestMissingSettingsTest::RunTest(const FString& Parameters)
{
	AddExpectedMessagePlain(TEXT("No class configured for enemy type"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("Assign an enemy class and a valid TargetPoint"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("Assign BP_DummyEnemy and DummySpawnPoint"), ELogVerbosity::Warning);
	MetropiaEnemyTestTests::FScopedWorld TestWorld;
	AMetropiaEnemyTestManagerActor* Manager = TestWorld.World->SpawnActor<AMetropiaEnemyTestManagerActor>();
	TestNull(TEXT("Unconfigured enemy class cannot spawn"), Manager->SpawnEnemy(EMetropiaEnemyTestType::Ghost));
	Manager->EnemyClasses.Add(EMetropiaEnemyTestType::Ghost, AMetropiaEnemyCharacterBase::StaticClass());
	TestNull(TEXT("Unassigned spawn point cannot spawn"), Manager->SpawnEnemy(EMetropiaEnemyTestType::Ghost));
	TestEqual(TEXT("Failed spawns do not increment the count"), Manager->GetSpawnedEnemyCount(), 0);

	ATargetPoint* SpawnPoint = TestWorld.World->SpawnActor<ATargetPoint>();
	SpawnPoint->SetActorLocation(FVector(1000.f, 0.f, 100.f));
	Manager->DummySpawnPoint = SpawnPoint;
	Manager->DummyEnemyClass = AMetropiaEnemyCharacterBase::StaticClass();
	AMetropiaEnemyCharacterBase* Dummy = Manager->RespawnDummy();
	if (!TestNotNull(TEXT("Configured dummy spawns"), Dummy))
	{
		return false;
	}
	Manager->DummySpawnPoint = nullptr;
	TestNull(TEXT("Invalid respawn settings reject the request"), Manager->RespawnDummy());
	TestTrue(TEXT("Invalid respawn settings preserve the existing dummy"), IsValid(Dummy));
	TestEqual(TEXT("Rejected respawn preserves the count"), Manager->GetSpawnedEnemyCount(), 1);
	Manager->RemoveAllEnemies();
	return true;
}

#endif
