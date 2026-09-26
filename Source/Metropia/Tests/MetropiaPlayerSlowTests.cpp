#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameplayCueManager.h"
#include "GameplayCueNotify_Actor.h"
#include "GameplayEffect.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "NiagaraComponent.h"
#include "NiagaraEmitterInstance.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraSystemInstanceController.h"
#include "UObject/Script.h"
#include "UObject/UObjectIterator.h"

namespace MetropiaPlayerSlowTests
{
constexpr const TCHAR* SlowEffectPath = TEXT("/Game/Blueprints/AbilitySystem/Metropia/Abilities/Melee/GA_EnemyMelee/GE_Debuff_Slow.GE_Debuff_Slow_C");
constexpr const TCHAR* SlowSystemPath = TEXT("/Game/Blueprints/Enemy/NS_PlayerSlow.NS_PlayerSlow");

struct FScopedWorld
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);

	FScopedWorld()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	}

	~FScopedWorld()
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}
};

TArray<UNiagaraComponent*> ActiveSlowComponents(UWorld* World, UNiagaraSystem* System)
{
	TArray<UNiagaraComponent*> Result;
	for (TObjectIterator<UNiagaraComponent> It; It; ++It)
	{
		if (IsValid(*It) && It->GetWorld() == World && It->GetAsset() == System && It->IsActive()
			&& It->GetSystemInstanceController()
			&& It->GetSystemInstanceController()->GetRequestedExecutionState() == ENiagaraExecutionState::Active)
		{
			Result.Add(*It);
		}
	}
	return Result;
}
}

// Detects missing GE cue wiring, duplicate FX, early removal during overlapping Slows,
// incorrect foot placement, and stale FX after target destruction.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaPlayerSlowFeedbackTest,
	"Metropia.PlayerSlow.FeedbackLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaPlayerSlowFeedbackTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaPlayerSlowTests;
	UClass* EffectClass = LoadClass<UGameplayEffect>(nullptr, SlowEffectPath);
	UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, SlowSystemPath);
	if (!TestNotNull(TEXT("Existing Slow effect loads"), EffectClass)
		|| !TestNotNull(TEXT("Existing Slow Niagara loads"), System))
	{
		return false;
	}

	const UGameplayEffect* Effect = EffectClass->GetDefaultObject<UGameplayEffect>();
	const FGameplayTag CueTag = FGameplayTag::RequestGameplayTag(TEXT("GameplayCue.Debuff.Slow"), false);
	const FGameplayTag SlowStateTag = FGameplayTag::RequestGameplayTag(TEXT("State.Debuff.Slow"), false);
	if (!TestTrue(TEXT("Slow effect grants the state tag that owns its persistent cue"),
		Effect->GetGrantedTags().HasTagExact(SlowStateTag)))
	{
		return false;
	}
	TestEqual(TEXT("Slow remains duration based"), Effect->DurationPolicy, EGameplayEffectDurationType::HasDuration);
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	// UE 5.7's GetStackingType is not exported by the installed GameplayAbilities DLL.
	TestEqual(TEXT("Existing stacking policy is preserved"), Effect->StackingType, EGameplayEffectStackingType::None);
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	System->WaitForCompilationComplete();
	if (!TestTrue(TEXT("Slow Niagara compiles and can run"), System->IsValid()))
	{
		return false;
	}

	UAbilitySystemGlobals::Get().InitGlobalData();
	UGameplayCueManager* CueManager = UAbilitySystemGlobals::Get().GetGameplayCueManager();
	CueManager->LoadNotifyForEditorPreview(CueTag);
	if (!TestNotNull(TEXT("Slow cue class loads before synchronous fixture runs"),
		LoadClass<AGameplayCueNotify_Actor>(nullptr, TEXT("/Game/Blueprints/GameplayCue/BP_Cue_PlayerSlow.BP_Cue_PlayerSlow_C"))))
	{
		return false;
	}
	FlushAsyncLoading();
	FScopedWorld TestWorld;
	AMetropiaCharacter* Player = TestWorld.World->SpawnActor<AMetropiaCharacter>(FVector(200.f, 300.f, 150.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Player spawned"), Player))
	{
		return false;
	}
	UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(Player, Player);
	ASC->AddAttributeSetSubobject(FindObjectChecked<UMetropiaAttributeSet>(Player, TEXT("AttributeSet")));
	ASC->SetNumericAttributeBase(UMetropiaAttributeSet::GetMoveSpeedMultiplierAttribute(), 1.f);
	const FGameplayTag MultiplierTag = FGameplayTag::RequestGameplayTag(TEXT("Debuff.Slow.Multiplier"));
	auto ApplySlow = [&]()
	{
		FGameplayEffectSpec Spec(Effect, ASC->MakeEffectContext(), 1.f);
		Spec.SetDuration(3.f, true);
		Spec.SetSetByCallerMagnitude(MultiplierTag, 0.7f);
		return ASC->ApplyGameplayEffectSpecToSelf(Spec);
	};

	const FActiveGameplayEffectHandle First = ApplySlow();
	TestTrue(TEXT("Slow creates an active effect"), First.IsValid());
	TestEqual(TEXT("Slow still applies its original speed modifier"),
		ASC->GetNumericAttribute(UMetropiaAttributeSet::GetMoveSpeedMultiplierAttribute()), 0.7f);
	TArray<UNiagaraComponent*> Components = ActiveSlowComponents(TestWorld.World, System);
	if (!TestEqual(TEXT("First Slow spawns one persistent FX"), Components.Num(), 1))
	{
		return false;
	}
	UNiagaraComponent* FX = Components[0];
	FX->AdvanceSimulation(180, 1.f / 60.f);
	int32 ParticleCount = 0;
	if (const auto Controller = FX->GetSystemInstanceController())
	{
		for (const auto& Emitter : Controller->GetSystemInstance_Unsafe()->GetEmitters())
		{
			ParticleCount += Emitter->GetNumParticles();
		}
	}
	TestTrue(FString::Printf(TEXT("Looping emitter maintains a small live particle count (actual %d)"), ParticleCount),
		ParticleCount >= 4 && ParticleCount <= 8);
	TestTrue(TEXT("FX attaches to player capsule"), FX->GetAttachParent() == Player->GetCapsuleComponent());
	const float FootZ = Player->GetActorLocation().Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	TestTrue(TEXT("FX origin stays near the feet"), FMath::Abs(FX->GetComponentLocation().Z - FootZ) <= 10.f);
	const FVector BeforeMove = FX->GetComponentLocation();
	Player->SetActorLocation(Player->GetActorLocation() + FVector(100.f, 0.f, 0.f));
	TestTrue(TEXT("Existing FX follows the moving player"), FX->GetComponentLocation().Equals(BeforeMove + FVector(100.f, 0.f, 0.f), 0.1f));

	const FActiveGameplayEffectHandle Second = ApplySlow();
	TestEqual(TEXT("Repeated Slow does not duplicate FX"), ActiveSlowComponents(TestWorld.World, System).Num(), 1);
	ASC->RemoveActiveGameplayEffect(First);
	TestEqual(TEXT("FX persists while another Slow is still active"), ActiveSlowComponents(TestWorld.World, System).Num(), 1);
	TestTrue(TEXT("Persistent cue remains registered for replication during overlap"), ASC->HasMatchingGameplayTag(CueTag));
	ASC->RemoveActiveGameplayEffect(Second);
	TestEqual(TEXT("Last Slow removal stops FX"), ActiveSlowComponents(TestWorld.World, System).Num(), 0);
	FX->AdvanceSimulation(1, 1.f / 60.f);
	int32 RemainingParticles = 0;
	if (const auto Controller = FX->GetSystemInstanceController())
	{
		if (const auto* Instance = Controller->GetSystemInstance_Unsafe())
		{
			for (const auto& Emitter : Instance->GetEmitters()) RemainingParticles += Emitter->GetNumParticles();
		}
	}
	TestEqual(TEXT("No visible particles remain after Slow removal"), RemainingParticles, 0);
	TestTrue(TEXT("Speed returns to the original multiplier"), FMath::IsNearlyEqual(
		ASC->GetNumericAttribute(UMetropiaAttributeSet::GetMoveSpeedMultiplierAttribute()), 1.f));

	ApplySlow();
	TestEqual(TEXT("Slow can reactivate after removal"), ActiveSlowComponents(TestWorld.World, System).Num(), 1);
	Player->Destroy();
	TestEqual(TEXT("Destroying the player stops FX"), ActiveSlowComponents(TestWorld.World, System).Num(), 0);
	return true;
}

#endif
