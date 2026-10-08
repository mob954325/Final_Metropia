#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Vision/MetropiaVisibilityGatedComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaEnemyVisibilityGatedAttachmentTest,
	"Metropia.Enemy.VisibilityGatedComponentAttached",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaEnemyVisibilityGatedAttachmentTest::RunTest(const FString& Parameters)
{
	const AMetropiaEnemyCharacterBase* EnemyDefaultObject = GetDefault<AMetropiaEnemyCharacterBase>();
	TestNotNull(TEXT("Enemy CDO exists."), EnemyDefaultObject);
	if (!EnemyDefaultObject)
	{
		return false;
	}

	TestNotNull(
		TEXT("Enemy has a VisibilityGatedComponent by default."),
		EnemyDefaultObject->GetVisibilityGatedComponent());

	return true;
}

#endif
