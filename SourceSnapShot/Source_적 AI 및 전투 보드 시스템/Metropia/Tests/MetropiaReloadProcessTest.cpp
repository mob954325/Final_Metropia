#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/AbilitySystem/Ability/MetropiaReloadAbility.h"

namespace
{
	class FMetropiaReloadAbilityProcessProbe : public UMetropiaReloadAbility
	{
	public:
		static float Percent(float Duration, float ElapsedTime)
		{
			return CalculateReloadProcessPercent(Duration, ElapsedTime);
		}

		static int32 RemainingSeconds(float Duration, float ElapsedTime)
		{
			return CalculateReloadRemainingSeconds(Duration, ElapsedTime);
		}

		static bool ShouldApplyFallback(bool bReloadApplied)
		{
			return ShouldApplyReloadWhenMontageFinishes(bReloadApplied);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaReloadProcessTest,
	"Metropia.Ability.Reload.ProcessCountdown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaReloadProcessTest::RunTest(const FString& Parameters)
{
	TestEqual(
		TEXT("A three second reload starts with three seconds remaining."),
		FMetropiaReloadAbilityProcessProbe::RemainingSeconds(3.0f, 0.0f),
		3);

	TestEqual(
		TEXT("A three second reload shows two seconds remaining after one second."),
		FMetropiaReloadAbilityProcessProbe::RemainingSeconds(3.0f, 1.0f),
		2);

	TestEqual(
		TEXT("A three second reload shows one second remaining just before completion."),
		FMetropiaReloadAbilityProcessProbe::RemainingSeconds(3.0f, 2.1f),
		1);

	TestEqual(
		TEXT("A completed reload has zero seconds remaining."),
		FMetropiaReloadAbilityProcessProbe::RemainingSeconds(3.0f, 3.0f),
		0);

	TestEqual(
		TEXT("Reload progress starts empty."),
		FMetropiaReloadAbilityProcessProbe::Percent(3.0f, 0.0f),
		0.0f);

	TestEqual(
		TEXT("Reload progress reaches half at the midpoint."),
		FMetropiaReloadAbilityProcessProbe::Percent(4.0f, 2.0f),
		0.5f);

	TestEqual(
		TEXT("Reload progress clamps at complete."),
		FMetropiaReloadAbilityProcessProbe::Percent(3.0f, 4.0f),
		1.0f);

	TestTrue(
		TEXT("Reload montage finish applies reload when the notify did not already apply it."),
		FMetropiaReloadAbilityProcessProbe::ShouldApplyFallback(false));

	TestFalse(
		TEXT("Reload montage finish does not apply reload twice after the notify already applied it."),
		FMetropiaReloadAbilityProcessProbe::ShouldApplyFallback(true));

	return true;
}

#endif
