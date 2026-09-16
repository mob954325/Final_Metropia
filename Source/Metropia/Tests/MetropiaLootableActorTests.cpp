#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/Actor/BattleBoard/MetropiaLootableActor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaLootableActorReplicationDefaultsTest,
	"Metropia.LootableActor.ReplicatesServerDropResults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaLootableActorReplicationDefaultsTest::RunTest(const FString& Parameters)
{
	const AMetropiaLootableActor* LootableActorDefaults = GetDefault<AMetropiaLootableActor>();
	TestTrue(TEXT("Lootable actors replicate server-authoritative inventory results"),
		LootableActorDefaults->GetIsReplicated());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaLootableActorDropCountTest,
	"Metropia.LootableActor.ResolvesInitialItemDropCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaLootableActorDropCountTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("An item without a drop table keeps its full count"),
		AMetropiaLootableActor::ResolveDropItemCount(nullptr, 50.f, 7), 7);

	TArray<FDropItemTable> DropTable;
	FDropItemTable FirstEntry;
	FirstEntry.ItemCount = 2;
	FirstEntry.ItemDropRate = 25.f;
	DropTable.Add(FirstEntry);

	FDropItemTable SecondEntry;
	SecondEntry.ItemCount = 5;
	SecondEntry.ItemDropRate = 50.f;
	DropTable.Add(SecondEntry);

	TestEqual(TEXT("A roll in the first cumulative range selects its count"),
		AMetropiaLootableActor::ResolveDropItemCount(&DropTable, 10.f, 10), 2);
	TestEqual(TEXT("A roll on the next range boundary selects the next count"),
		AMetropiaLootableActor::ResolveDropItemCount(&DropTable, 25.f, 10), 5);
	TestEqual(TEXT("A roll outside the cumulative rate drops no item"),
		AMetropiaLootableActor::ResolveDropItemCount(&DropTable, 75.f, 10), 0);
	TestEqual(TEXT("The selected count cannot exceed the available stack"),
		AMetropiaLootableActor::ResolveDropItemCount(&DropTable, 25.f, 3), 3);

	return true;
}

#endif
