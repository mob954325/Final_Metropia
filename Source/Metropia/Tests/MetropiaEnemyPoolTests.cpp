#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Enemy/MetropiaEnemyMimicChest.h"
#include "Metropia/Enemy/MetropiaEnemyPoolSubsystem.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "UObject/Script.h"

// 적 풀(UMetropiaEnemyPoolSubsystem)의 Acquire/Release와 ResetForReuse의 핵심 동작을 검증한다.
// BeginPlay가 돌지 않는 테스트 월드이므로 BeginPlay에서만 만드는 것(어빌리티, 위젯)은 검증하지 않는다.
namespace MetropiaEnemyPoolTests
{
struct FFixture
{
	FEditorScriptExecutionGuard ScriptGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	UMetropiaEnemyPoolSubsystem* Pool = nullptr;
	TArray<TWeakObjectPtr<AMetropiaEnemyCharacterBase>> Spawned;

	FFixture()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		Pool = World->GetSubsystem<UMetropiaEnemyPoolSubsystem>();
	}

	~FFixture()
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	AMetropiaEnemyCharacterBase* Acquire(TSubclassOf<AMetropiaEnemyCharacterBase> Class, const FVector& Location)
	{
		AMetropiaEnemyCharacterBase* Enemy = Pool ? Pool->Acquire(Class, Location, FRotator::ZeroRotator) : nullptr;
		Spawned.Add(Enemy);
		return Enemy;
	}
};

// 풀 사용 여부(콘솔 변수)를 테스트 동안만 바꾸고 되돌린다.
struct FScopedCVar
{
	IConsoleVariable* Variable = nullptr;
	int32 Previous = 0;

	FScopedCVar(const TCHAR* Name, int32 Value)
	{
		Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		if (Variable)
		{
			Previous = Variable->GetInt();
			Variable->Set(Value, ECVF_SetByCode);
		}
	}

	~FScopedCVar()
	{
		if (Variable)
		{
			Variable->Set(Previous, ECVF_SetByCode);
		}
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyPoolReuseTest,
	"Metropia.EnemyPool.ReleasedEnemyIsReusedAlive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyPoolReuseTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyPoolTests::FFixture F;
	if (!TestNotNull(TEXT("Pool subsystem exists"), F.Pool)) return false;

	AMetropiaEnemyCharacterBase* Enemy = F.Acquire(AMetropiaEnemyCharacterBase::StaticClass(), FVector(0.f, 0.f, 300.f));
	if (!TestNotNull(TEXT("Enemy acquired"), Enemy)) return false;
	TestTrue(TEXT("Acquired enemy is a pooled instance"), Enemy->IsPooledInstance());
	TestFalse(TEXT("Acquired enemy is not idle"), Enemy->IsPooledIdle());

	// 죽은 적도 반환되고 다시 살아나야 한다.
	IMetropiaCombatInterface::Execute_Die(Enemy, nullptr);
	TestTrue(TEXT("Enemy died"), IMetropiaCombatInterface::Execute_IsDead(Enemy));

	UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Enemy);
	TestTrue(TEXT("Released enemy is idle"), Enemy->IsPooledIdle());
	TestTrue(TEXT("Released enemy is hidden"), Enemy->IsHidden());
	TestFalse(TEXT("Released enemy has collision disabled"), Enemy->GetActorEnableCollision());
	TestEqual(TEXT("Pool holds the released enemy"), F.Pool->GetPooledCount(AMetropiaEnemyCharacterBase::StaticClass()), 1);

	AMetropiaEnemyCharacterBase* Reused = F.Acquire(AMetropiaEnemyCharacterBase::StaticClass(), FVector(1000.f, 0.f, 300.f));
	TestTrue(TEXT("Acquire returns the pooled instance"), Reused == Enemy);
	if (!Reused) return false;

	TestFalse(TEXT("Reused enemy is not idle"), Reused->IsPooledIdle());
	TestFalse(TEXT("Reused enemy is visible"), Reused->IsHidden());
	TestTrue(TEXT("Reused enemy has collision enabled"), Reused->GetActorEnableCollision());
	TestFalse(TEXT("Reused enemy is alive again"), IMetropiaCombatInterface::Execute_IsDead(Reused));
	TestEqual(TEXT("Reused enemy starts idle"), Reused->GetState(), EEnemyState::Idle);
	TestTrue(TEXT("Reused enemy was moved to the new spot"),
		FVector::Dist(Reused->GetActorLocation(), FVector(1000.f, 0.f, 300.f)) < 200.f);
	TestEqual(TEXT("Pool is empty after reuse"), F.Pool->GetPooledCount(AMetropiaEnemyCharacterBase::StaticClass()), 0);

	// 두 번째 생에서도 다시 죽을 수 있어야 한다(사망 처리 가드가 풀렸는지).
	IMetropiaCombatInterface::Execute_Die(Reused, nullptr);
	TestTrue(TEXT("Enemy dies again in its second life"), IMetropiaCombatInterface::Execute_IsDead(Reused));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyPoolNonPoolableTest,
	"Metropia.EnemyPool.NonPoolableClassUsesPlainSpawnAndDestroy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyPoolNonPoolableTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyPoolTests::FFixture F;
	if (!TestNotNull(TEXT("Pool subsystem exists"), F.Pool)) return false;

	AMetropiaEnemyCharacterBase* Mimic = F.Acquire(AMetropiaEnemyMimicChest::StaticClass(), FVector(0.f, 0.f, 300.f));
	if (!TestNotNull(TEXT("Mimic acquired"), Mimic)) return false;
	TestFalse(TEXT("Mimic is excluded from pooling"), Mimic->IsPooledInstance());

	const TWeakObjectPtr<AMetropiaEnemyCharacterBase> Weak = Mimic;
	UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Mimic);
	TestFalse(TEXT("Non-pooled enemy is destroyed"), Weak.IsValid() && IsValid(Weak.Get()));
	TestEqual(TEXT("Nothing was pooled"), F.Pool->GetPooledCount(AMetropiaEnemyMimicChest::StaticClass()), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyPoolCapAndNotifyTest,
	"Metropia.EnemyPool.CapDestroysOverflowAndReleaseNotifiesOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyPoolCapAndNotifyTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyPoolTests::FScopedCVar MaxPerClass(TEXT("Metropia.EnemyPool.MaxPerClass"), 1);
	MetropiaEnemyPoolTests::FFixture F;
	if (!TestNotNull(TEXT("Pool subsystem exists"), F.Pool)) return false;

	AMetropiaEnemyCharacterBase* First = F.Acquire(AMetropiaEnemyCharacterBase::StaticClass(), FVector(0.f, 0.f, 300.f));
	AMetropiaEnemyCharacterBase* Second = F.Acquire(AMetropiaEnemyCharacterBase::StaticClass(), FVector(2000.f, 0.f, 300.f));
	if (!TestNotNull(TEXT("First acquired"), First) || !TestNotNull(TEXT("Second acquired"), Second)) return false;

	int32 FirstReleased = 0;
	First->OnReleasedToPool.AddLambda([&FirstReleased](AMetropiaEnemyCharacterBase*) { ++FirstReleased; });

	UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(First);
	UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(First); // 이미 쉬는 적을 다시 반환해도 알림은 한 번이다.
	TestEqual(TEXT("Release notifies once"), FirstReleased, 1);

	const TWeakObjectPtr<AMetropiaEnemyCharacterBase> WeakSecond = Second;
	UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(Second);
	TestEqual(TEXT("Pool respects the per-class cap"), F.Pool->GetPooledCount(AMetropiaEnemyCharacterBase::StaticClass()), 1);
	TestFalse(TEXT("Overflow enemy is destroyed"), WeakSecond.IsValid() && IsValid(WeakSecond.Get()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyPoolDisabledTest,
	"Metropia.EnemyPool.DisabledCVarSkipsPooling",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnemyPoolDisabledTest::RunTest(const FString& Parameters)
{
	MetropiaEnemyPoolTests::FScopedCVar Enable(TEXT("Metropia.EnemyPool.Enable"), 0);
	MetropiaEnemyPoolTests::FFixture F;
	if (!TestNotNull(TEXT("Pool subsystem exists"), F.Pool)) return false;

	AMetropiaEnemyCharacterBase* Enemy = F.Acquire(AMetropiaEnemyCharacterBase::StaticClass(), FVector(0.f, 0.f, 300.f));
	if (!TestNotNull(TEXT("Enemy acquired"), Enemy)) return false;
	TestFalse(TEXT("Disabled pool does not mark pooled instances"), Enemy->IsPooledInstance());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
