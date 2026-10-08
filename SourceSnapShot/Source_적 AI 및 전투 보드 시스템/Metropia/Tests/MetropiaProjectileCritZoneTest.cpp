/*
* [260714] 탄착 치명타 존(구) 판정 자동화 테스트 신규 작성
* @date 2026-07-14
*/

#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Actor/Item/MetropiaProjectile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaProjectileCritZoneTest,
	"Metropia.Projectile.CritZoneJudgment",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaProjectileCritZoneTest::RunTest(const FString& Parameters)
{
	const FVector Center(1000.f, 0.f, 100.f);

	TestTrue(
		TEXT("반지름 안의 탄착점은 치명타 존 안이다."),
		AMetropiaProjectile::IsInsideCritZone(Center, 100.f, Center + FVector(50.f, 0.f, 0.f)));

	TestTrue(
		TEXT("경계면 탄착점은 치명타 존 안으로 인정한다."),
		AMetropiaProjectile::IsInsideCritZone(Center, 100.f, Center + FVector(100.f, 0.f, 0.f)));

	TestFalse(
		TEXT("반지름 밖의 탄착점은 치명타 존 밖이다."),
		AMetropiaProjectile::IsInsideCritZone(Center, 100.f, Center + FVector(101.f, 0.f, 0.f)));

	TestFalse(
		TEXT("반지름 0 이하면 치명타 판정이 비활성화된다."),
		AMetropiaProjectile::IsInsideCritZone(Center, 0.f, Center));

	return true;
}

#endif
