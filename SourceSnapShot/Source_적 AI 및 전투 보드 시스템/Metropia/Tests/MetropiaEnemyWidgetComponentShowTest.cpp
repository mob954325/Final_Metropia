#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyWidgetComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaEnemyWidgetComponentShowTest,
	"Metropia.Enemy.WidgetComponentShowWidgetNullSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaEnemyWidgetComponentShowTest::RunTest(const FString& Parameters)
{
	UMetropiaEnemyWidgetComponent* WidgetComponent = NewObject<UMetropiaEnemyWidgetComponent>();
	TestNotNull(TEXT("Widget component can be constructed standalone."), WidgetComponent);
	if (!WidgetComponent)
	{
		return false;
	}

	// CachedCharacterHealthBar가 아직 없는 상태에서 호출해도 크래시 없이 통과해야 한다.
	WidgetComponent->ShowWidget();
	WidgetComponent->HiddenWidget();

	return true;
}

#endif
