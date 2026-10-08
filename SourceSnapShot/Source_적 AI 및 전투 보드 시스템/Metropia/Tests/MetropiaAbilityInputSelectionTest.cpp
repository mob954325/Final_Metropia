#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/Ability/MetropiaGameplayAbility.h"

namespace
{
	class FMetropiaAbilityInputSelectionProbe : public UMetropiaAbilitySystemComponent
	{
	public:
		static FGameplayAbilitySpec* SelectBest(TArray<FGameplayAbilitySpec*>& AbilitySpecs)
		{
			return SelectBestInputAbilitySpec(AbilitySpecs);
		}

		static const FGameplayAbilityActivationInfo& InputEventActivationInfo(const FGameplayAbilitySpec& AbilitySpec)
		{
			return GetInputEventActivationInfo(AbilitySpec);
		}
	};

	FGameplayAbilitySpec MakeInputAbilitySpec(const int32 InputActivationPriority)
	{
		UMetropiaGameplayAbility* Ability = NewObject<UMetropiaGameplayAbility>();
		Ability->InputActivationPriority = InputActivationPriority;
		return FGameplayAbilitySpec(Ability, 1);
	}

	FPredictionKey MakePredictionKey(const int16 Key)
	{
		FPredictionKey PredictionKey;
		PredictionKey.Current = Key;
		return PredictionKey;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaAbilityInputSelectionTest,
	"Metropia.Ability.Input.SelectsHighestPriorityForSharedInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAbilityInputSelectionTest::RunTest(const FString& Parameters)
{
	FGameplayAbilitySpec LowPrioritySpec = MakeInputAbilitySpec(0);
	FGameplayAbilitySpec HighPrioritySpec = MakeInputAbilitySpec(10);

	TArray<FGameplayAbilitySpec*> PriorityCandidates;
	PriorityCandidates.Add(&LowPrioritySpec);
	PriorityCandidates.Add(&HighPrioritySpec);

	TestTrue(
		TEXT("Highest input activation priority wins when multiple abilities share one input."),
		FMetropiaAbilityInputSelectionProbe::SelectBest(PriorityCandidates) == &HighPrioritySpec);

	FGameplayAbilitySpec FirstEqualPrioritySpec = MakeInputAbilitySpec(5);
	FGameplayAbilitySpec SecondEqualPrioritySpec = MakeInputAbilitySpec(5);

	TArray<FGameplayAbilitySpec*> StableOrderCandidates;
	StableOrderCandidates.Add(&FirstEqualPrioritySpec);
	StableOrderCandidates.Add(&SecondEqualPrioritySpec);

	TestTrue(
		TEXT("Startup ability order is preserved when input priorities are equal."),
		FMetropiaAbilityInputSelectionProbe::SelectBest(StableOrderCandidates) == &FirstEqualPrioritySpec);

	FGameplayAbilitySpec ActiveInstancedSpec = MakeInputAbilitySpec(0);
	UMetropiaGameplayAbility* ActiveInstance = NewObject<UMetropiaGameplayAbility>();

	FGameplayAbilityActivationInfo InstanceActivationInfo;
	InstanceActivationInfo.ServerSetActivationPredictionKey(MakePredictionKey(22));
	//ActiveInstance->SetCurrentActivationInfo(InstanceActivationInfo);
	ActiveInstancedSpec.NonReplicatedInstances.Add(ActiveInstance);

	TestEqual(
		TEXT("Input replicated events use the active ability instance prediction key for instanced abilities."),
		FMetropiaAbilityInputSelectionProbe::InputEventActivationInfo(ActiveInstancedSpec).GetActivationPredictionKey(),
		InstanceActivationInfo.GetActivationPredictionKey());

	return true;
}

#endif
