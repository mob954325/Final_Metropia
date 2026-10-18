#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"

namespace MetropiaCookingLaneMoveTests
{
// 장사 라운드 A/D 레인 이동의 정차 지점 정렬과 목표 인덱스 계산을 검증한다.
struct FScopedWorld
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);

	FScopedWorld()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	}

	~FScopedWorld()
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	ATargetPoint* SpawnStop(const FVector& Location) const
	{
		return World->SpawnActor<ATargetPoint>(Location, FRotator::ZeroRotator);
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingLaneSortTest,
	"Metropia.Cooking.LaneMove.SortsStopsLeftToRightByControlRotation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingLaneSortTest::RunTest(const FString& Parameters)
{
	MetropiaCookingLaneMoveTests::FScopedWorld Fixture;

	// 배치 순서와 무관하게 정렬되어야 한다.
	ATargetPoint* Far = Fixture.SpawnStop(FVector(0.f, 300.f, 0.f));
	ATargetPoint* Left = Fixture.SpawnStop(FVector(0.f, -300.f, 0.f));
	ATargetPoint* Mid = Fixture.SpawnStop(FVector(0.f, 100.f, 0.f));
	ATargetPoint* Center = Fixture.SpawnStop(FVector(0.f, 0.f, 0.f));

	TArray<ATargetPoint*> Stops = { Far, Left, Mid, Center };
	AMeropiaCookingPlayerController::SortLaneStopsLeftToRight(Stops, FRotator::ZeroRotator);
	TestEqual(TEXT("Yaw 0: leftmost first"), Stops[0], Left);
	TestEqual(TEXT("Yaw 0: second"), Stops[1], Center);
	TestEqual(TEXT("Yaw 0: third"), Stops[2], Mid);
	TestEqual(TEXT("Yaw 0: rightmost last"), Stops[3], Far);

	// 컨트롤 로테이션이 90도면 오른쪽 축이 -X라서 X가 큰 쪽이 왼쪽이다.
	ATargetPoint* North = Fixture.SpawnStop(FVector(500.f, 0.f, 0.f));
	ATargetPoint* South = Fixture.SpawnStop(FVector(-500.f, 0.f, 0.f));
	TArray<ATargetPoint*> Rotated = { South, North };
	AMeropiaCookingPlayerController::SortLaneStopsLeftToRight(Rotated, FRotator(0.f, 90.f, 0.f));
	TestEqual(TEXT("Yaw 90: +X is on the left"), Rotated[0], North);
	TestEqual(TEXT("Yaw 90: -X is on the right"), Rotated[1], South);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingLaneResolveTargetTest,
	"Metropia.Cooking.LaneMove.ResolvesTargetIndex",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingLaneResolveTargetTest::RunTest(const FString& Parameters)
{
	const TArray<float> Offsets = { -300.f, 0.f, 300.f, 600.f };
	constexpr float Tolerance = 20.f;

	// 정차 지점에 서 있으면 한 칸씩 이동한다.
	TestEqual(TEXT("D from stop 1 goes to stop 2"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, 1, 0.f, +1, Tolerance), 2);
	TestEqual(TEXT("A from stop 1 goes to stop 0"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, 1, 0.f, -1, Tolerance), 0);

	// 양 끝에서는 더 가지 않는다.
	TestEqual(TEXT("A at the left end stays"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, 0, -300.f, -1, Tolerance), (int32)INDEX_NONE);
	TestEqual(TEXT("D at the right end stays"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, 3, 600.f, +1, Tolerance), (int32)INDEX_NONE);

	// 어디에도 서 있지 않으면 누른 방향에서 가장 가까운 지점으로 간다.
	TestEqual(TEXT("D between stops 1 and 2 goes to stop 2"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, INDEX_NONE, 100.f, +1, Tolerance), 2);
	TestEqual(TEXT("A between stops 1 and 2 goes to stop 1"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, INDEX_NONE, 100.f, -1, Tolerance), 1);
	TestEqual(TEXT("D beyond the last stop has nowhere to go"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, INDEX_NONE, 700.f, +1, Tolerance), (int32)INDEX_NONE);
	TestEqual(TEXT("A before the first stop has nowhere to go"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, INDEX_NONE, -400.f, -1, Tolerance), (int32)INDEX_NONE);

	// 이미 허용 오차 안에 있는 지점은 건너뛰고 다음 지점으로 간다.
	TestEqual(TEXT("D standing within tolerance of stop 1 skips it"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, INDEX_NONE, 10.f, +1, Tolerance), 2);

	// 빈 목록과 방향 0은 이동하지 않는다.
	TestEqual(TEXT("Empty stops"),
		AMeropiaCookingPlayerController::ResolveLaneTarget({}, INDEX_NONE, 0.f, +1, Tolerance), (int32)INDEX_NONE);
	TestEqual(TEXT("Zero direction"),
		AMeropiaCookingPlayerController::ResolveLaneTarget(Offsets, 1, 0.f, 0, Tolerance), (int32)INDEX_NONE);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
