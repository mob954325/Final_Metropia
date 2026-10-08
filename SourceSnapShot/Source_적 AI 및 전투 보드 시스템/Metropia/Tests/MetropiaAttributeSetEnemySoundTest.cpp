#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Actor/Item/MetropiaProjectile.h"

namespace
{
	class FMetropiaAttributeSetEnemySoundProbe : public UMetropiaAttributeSet
	{
	public:
		static FName GetAttackedSoundId(const UObject* SourceObject)
		{
			return GetEnemyAttackedSoundIdForSourceObject(SourceObject);
		}

		static FName GetPlayerHitSoundId()
		{
			return UMetropiaAttributeSet::GetPlayerHitSoundId();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaAttributeSetEnemySoundTest,
	"Metropia.Ability.AttributeSet.EnemyAttackedSoundSource",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaAttributeSetEnemySoundTest::RunTest(const FString& Parameters)
{
	TestEqual(
		TEXT("Direct player damage uses the melee attacked enemy SFX."),
		FMetropiaAttributeSetEnemySoundProbe::GetAttackedSoundId(nullptr),
		FName(TEXT("SFX_Enemy_Melee_Attacked")));

	TestEqual(
		TEXT("Projectile player damage uses the ranged attacked enemy SFX."),
		FMetropiaAttributeSetEnemySoundProbe::GetAttackedSoundId(GetDefault<AMetropiaProjectile>()),
		FName(TEXT("SFX_Enemy_Ranged_Attacked")));

	TestEqual(
		TEXT("Player hit damage uses the player hit SFX."),
		FMetropiaAttributeSetEnemySoundProbe::GetPlayerHitSoundId(),
		FName(TEXT("SFX_Player_Hit")));

	return true;
}

#endif
