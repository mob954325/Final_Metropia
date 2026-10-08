/*
* [260812] 장전 남은 비율 계산 테스트 신규 작성
*/

/**
 * @brief	UMetropiaWidgetController::CalculateRemainingRatio 검증
 * @date	2026-08-12
 */

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Metropia/Components/UI/Reload/MetropiaReloadWidgetController.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaReloadRemainingRatioTest,
	"Metropia.UI.Reload.RemainingRatio",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaReloadRemainingRatioTest::RunTest(const FString& Parameters)
{
	// 시작 시점은 가득 찬 상태다
	TestEqual(TEXT("경과 0이면 1.0"), UMetropiaReloadWidgetController::CalculateRemainingRatio(2.0f, 0.0f), 1.0f);

	// 절반 경과면 절반 남는다
	TestEqual(TEXT("절반 경과면 0.5"), UMetropiaReloadWidgetController::CalculateRemainingRatio(2.0f, 1.0f), 0.5f);

	// 정확히 완료 시점은 0이다
	TestEqual(TEXT("완료 시점은 0.0"), UMetropiaReloadWidgetController::CalculateRemainingRatio(2.0f, 2.0f), 0.0f);

	// 타이머가 한 틱 늦게 돌아 경과가 Duration을 넘겨도 음수가 되지 않는다
	TestEqual(TEXT("초과 경과는 0으로 클램프"), UMetropiaReloadWidgetController::CalculateRemainingRatio(2.0f, 5.0f), 0.0f);

	// 시작 시각이 미래로 잡히는 경우(음수 경과)에도 1을 넘지 않는다
	TestEqual(TEXT("음수 경과는 1.0으로 클램프"), UMetropiaReloadWidgetController::CalculateRemainingRatio(2.0f, -1.0f), 1.0f);

	// State.Reloading은 ActivateAbility보다 먼저 오므로 첫 호출 시 Duration이 아직 0이다.
	// 이때는 "아직 시작 전"이므로 가득 찬 상태로 본다. 어빌리티의 CalculateReloadProcessPercent가
	// 같은 상황을 '완료'로 보는 것과 반대 규약이다.
	TestEqual(TEXT("Duration 0이면 경과와 무관하게 1.0"), UMetropiaReloadWidgetController::CalculateRemainingRatio(0.0f, 0.0f), 1.0f);
	TestEqual(TEXT("Duration 0이면 경과가 커도 1.0"), UMetropiaReloadWidgetController::CalculateRemainingRatio(0.0f, 3.0f), 1.0f);

	// 음수 Duration도 같은 규약으로 처리한다
	TestEqual(TEXT("음수 Duration이면 1.0"), UMetropiaReloadWidgetController::CalculateRemainingRatio(-1.0f, 0.5f), 1.0f);

	return true;
}

#endif
