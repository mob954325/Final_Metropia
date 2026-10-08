#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Vision/MetropiaVisionVignetteComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaVisionVignetteComponentTest,
	"Metropia.Vision.VignetteUpdateGuard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaVisionVignetteComponentTest::RunTest(const FString& Parameters)
{
	TestFalse(
		TEXT("Vignette does not update when VisionMPC is not assigned."),
		UMetropiaVisionVignetteComponent::ShouldUpdateVisionMPC(nullptr));

	return true;
}

#endif
