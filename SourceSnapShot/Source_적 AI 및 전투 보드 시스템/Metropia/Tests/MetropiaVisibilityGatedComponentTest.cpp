#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Vision/MetropiaVisibilityGatedComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaVisibilityGatedComponentTest,
	"Metropia.Vision.VisibilityGatedCondition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaVisibilityGatedComponentTest::RunTest(const FString& Parameters)
{
	TestTrue(
		TEXT("Visible when within radius, not blocked, and within field of view."),
		UMetropiaVisibilityGatedComponent::ShouldBeVisible(100.f * 100.f, 1500.f * 1500.f, false, true));

	TestFalse(
		TEXT("Hidden when within radius but trace is blocked by a wall."),
		UMetropiaVisibilityGatedComponent::ShouldBeVisible(100.f * 100.f, 1500.f * 1500.f, true, true));

	TestFalse(
		TEXT("Hidden when outside vision radius even if trace is not blocked."),
		UMetropiaVisibilityGatedComponent::ShouldBeVisible(2000.f * 2000.f, 1500.f * 1500.f, false, true));

	TestFalse(
		TEXT("Hidden when within radius and not blocked but outside the field of view cone."),
		UMetropiaVisibilityGatedComponent::ShouldBeVisible(100.f * 100.f, 1500.f * 1500.f, false, false));

	return true;
}

#endif
