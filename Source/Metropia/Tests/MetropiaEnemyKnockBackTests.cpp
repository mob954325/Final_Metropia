#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "TimerManager.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "UObject/Script.h"
#include "UObject/UnrealType.h"

namespace MetropiaEnemyKnockBackTests
{
struct FFixture
{
	FEditorScriptExecutionGuard ScriptGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	AMetropiaEnemyCharacterBase* Enemy = nullptr;
	AActor* Attacker = nullptr;

	FFixture()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		Enemy = World->SpawnActor<AMetropiaEnemyCharacterBase>();
		Attacker = World->SpawnActor<AActor>();
		Enemy->SetActorLocation(FVector(200.f, 0.f, 0.f));
		Enemy->GetCharacterMovement()->Activate(true);
		Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		SetFloat(TEXT("HitKnockBackDamageThreshold"), 100.f);
		SetFloat(TEXT("HitKnockBackDamageResetDelay"), 3.f);
	}

	~FFixture()
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	void SetFloat(const TCHAR* Name, float Value)
	{
		FindFProperty<FFloatProperty>(Enemy->GetClass(), Name)->SetPropertyValue_InContainer(Enemy, Value);
	}

	float Accumulated() const
	{
		return FindFProperty<FFloatProperty>(Enemy->GetClass(), TEXT("AccumulatedHitKnockBackDamage"))
			->GetPropertyValue_InContainer(Enemy);
	}

	FVector Hit(float Damage, const FMetropiaAirKnockBack& Air = FMetropiaAirKnockBack())
	{
		Enemy->GetCharacterMovement()->ClearAccumulatedForces();
		Enemy->SetIncomingKnockBack(0.f, Air, Damage);
		IMetropiaCombatInterface::Execute_OnHit(Enemy, Attacker, Enemy);
		return Enemy->GetCharacterMovement()->PendingLaunchVelocity;
	}

	void Advance(float Seconds)
	{
		// 타이머 매니저가 각 호출을 새로운 프레임으로 처리하도록 한다.
		++GFrameCounter;
		World->GetTimerManager().Tick(Seconds);
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyKnockBackThresholdTest,
	"Metropia.Enemy.KnockBack.DamageThresholdAndConsumption",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyKnockBackThresholdTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyKnockBackTests::FFixture F;
	TestTrue(TEXT("First hit does not launch"), F.Hit(40.f).IsNearlyZero());
	TestTrue(TEXT("Second hit does not launch"), F.Hit(30.f).IsNearlyZero());
	TestEqual(TEXT("Damage accumulates"), F.Accumulated(), 70.f);
	TestTrue(TEXT("Exact threshold launches away from attacker"), F.Hit(30.f).Equals(FVector(260.f, 0.f, 0.f)));
	TestEqual(TEXT("Launch consumes accumulated damage"), F.Accumulated(), 0.f);
	TestTrue(TEXT("Overshoot launches once"), F.Hit(150.f).Equals(FVector(260.f, 0.f, 0.f)));
	TestEqual(TEXT("Excess damage is discarded"), F.Accumulated(), 0.f);
	TestTrue(TEXT("Next accumulation starts fresh"), F.Hit(10.f).IsNearlyZero());
	F.Enemy->GetCharacterMovement()->ClearAccumulatedForces();
	IMetropiaCombatInterface::Execute_OnHit(F.Enemy, F.Attacker, F.Enemy);
	TestEqual(TEXT("Repeated OnHit does not reuse incoming damage"), F.Accumulated(), 10.f);
	TestTrue(TEXT("Zero damage does not launch"), F.Hit(0.f).IsNearlyZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyKnockBackResetTest,
	"Metropia.Enemy.KnockBack.ResetDelayRestartsAfterLastHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyKnockBackResetTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyKnockBackTests::FFixture F;
	F.Hit(40.f);
	F.Advance(0.f);
	F.Advance(2.f);
	TestEqual(TEXT("Damage remains before timeout"), F.Accumulated(), 40.f);
	F.Hit(30.f);
	F.Advance(2.f);
	TestEqual(TEXT("New hit restarts timeout"), F.Accumulated(), 70.f);
	F.Advance(1.1f);
	TestEqual(TEXT("Timeout clears accumulated damage"), F.Accumulated(), 0.f);
	TestTrue(TEXT("Damage after timeout starts fresh"), F.Hit(30.f).IsNearlyZero());
	TestEqual(TEXT("Fresh accumulated damage"), F.Accumulated(), 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyKnockBackAirTest,
	"Metropia.Enemy.KnockBack.AirThresholdAndZeroThreshold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyKnockBackAirTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyKnockBackTests::FFixture F;
	FMetropiaAirKnockBack Air;
	Air.bEnabled = true;
	Air.HorizontalSpeed = 400.f;
	Air.VerticalSpeed = 500.f;
	F.Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	TestTrue(TEXT("Air launch waits for threshold"), F.Hit(50.f, Air).IsNearlyZero());
	TestTrue(TEXT("Threshold uses triggering attack air settings"), F.Hit(50.f, Air).Equals(FVector(400.f, 0.f, 500.f)));
	TestEqual(TEXT("Air launch clears accumulated damage"), F.Accumulated(), 0.f);
	F.SetFloat(TEXT("HitKnockBackDamageThreshold"), 0.f);
	TestFalse(TEXT("Zero threshold launches on any positive damage"), F.Hit(1.f).IsNearlyZero());
	TestTrue(TEXT("Zero damage still does not launch"), F.Hit(0.f).IsNearlyZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyKnockBackDamageEffectTest,
	"Metropia.Enemy.KnockBack.GameplayEffectPassesActualDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyKnockBackDamageEffectTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyKnockBackTests::FFixture F;
	UAbilitySystemComponent* ASC = F.Enemy->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(F.Enemy, F.Enemy);
	UMetropiaAttributeSet* Attributes = Cast<UMetropiaAttributeSet>(
		FindFProperty<FObjectPropertyBase>(F.Enemy->GetClass(), TEXT("AttributeSet"))
			->GetObjectPropertyValue_InContainer(F.Enemy));
	if (!TestNotNull(TEXT("Enemy attributes registered"), Attributes))
	{
		return false;
	}
	ASC->AddAttributeSetSubobject(Attributes);
	Attributes->SetMaxHealth(1000.f);
	Attributes->SetHealth(1000.f);
	UGameplayEffect* Effect = NewObject<UGameplayEffect>();
	Effect->DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo& Modifier = Effect->Modifiers.AddDefaulted_GetRef();
	Modifier.Attribute = UMetropiaAttributeSet::GetIncomingDamageAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FScalableFloat(50.f);
	AMetropiaEnemyCharacterBase* Source = F.World->SpawnActor<AMetropiaEnemyCharacterBase>();
	Source->GetAbilitySystemComponent()->InitAbilityActorInfo(Source, Source);
	FGameplayEffectContextHandle Context = Source->GetAbilitySystemComponent()->MakeEffectContext();
	ASC->ApplyGameplayEffectToSelf(Effect, 1.f, Context);
	TestEqual(TEXT("First effect reduces health"), Attributes->GetHealth(), 950.f);
	TestEqual(TEXT("First effect accumulates actual damage"), F.Accumulated(), 50.f);
	TestTrue(TEXT("First effect does not launch"), F.Enemy->GetCharacterMovement()->PendingLaunchVelocity.IsNearlyZero());
	ASC->ApplyGameplayEffectToSelf(Effect, 1.f, Context);
	TestEqual(TEXT("Second effect reduces health"), Attributes->GetHealth(), 900.f);
	TestEqual(TEXT("Threshold clears accumulation"), F.Accumulated(), 0.f);
	TestFalse(TEXT("Second effect launches enemy"), F.Enemy->GetCharacterMovement()->PendingLaunchVelocity.IsNearlyZero());
	return true;
}

#endif
