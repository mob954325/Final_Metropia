#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/AbilitySystem/Ability/MetropiaRangedAttack.h"

namespace
{
	class FMetropiaRangedAttackDryFireProbe : public UMetropiaRangedAttack
	{
	public:
		static bool ShouldPlay(bool bHasEquippedRangedWeapon, bool bHasAmmoForShot)
		{
			return ShouldPlayDryFireSFXForState(bHasEquippedRangedWeapon, bHasAmmoForShot);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaRangedAttackDryFireTest,
	"Metropia.Ability.RangedAttack.DryFireCondition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaRangedAttackDryFireTest::RunTest(const FString& Parameters)
{
	TestTrue(
		TEXT("Dry fire SFX plays when a ranged weapon is equipped and no shot ammo exists."),
		FMetropiaRangedAttackDryFireProbe::ShouldPlay(true, false));

	TestFalse(
		TEXT("Dry fire SFX does not play without an equipped ranged weapon."),
		FMetropiaRangedAttackDryFireProbe::ShouldPlay(false, false));

	TestFalse(
		TEXT("Dry fire SFX does not play when shot ammo exists."),
		FMetropiaRangedAttackDryFireProbe::ShouldPlay(true, true));

	return true;
}

#endif
