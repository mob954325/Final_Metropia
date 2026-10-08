#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Vision/MetropiaVisionVignetteComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaCharacterVisionVignetteAttachmentTest,
	"Metropia.Character.VisionVignetteComponentAttached",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCharacterVisionVignetteAttachmentTest::RunTest(const FString& Parameters)
{
	const AMetropiaCharacter* CharacterDefaultObject = GetDefault<AMetropiaCharacter>();
	TestNotNull(TEXT("Character CDO exists."), CharacterDefaultObject);
	if (!CharacterDefaultObject)
	{
		return false;
	}

	TestNotNull(
		TEXT("Character has a VisionVignetteComponent by default."),
		CharacterDefaultObject->GetVisionVignetteComponent());

	return true;
}

#endif
