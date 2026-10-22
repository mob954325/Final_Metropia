#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerOrderStockPriorityTest,
	"Metropia.Cooking.CustomerSpawner.Orders.NormalOnlyWhenStockOrdersUnavailable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerOrderStockPriorityTest::RunTest(const FString& Parameters)
{
	struct FScopedOrderSession
	{
		FEditorScriptExecutionGuard ScriptExecutionGuard;
		UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
		UWorld* World = nullptr;

		FScopedOrderSession()
		{
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
		}

		~FScopedOrderSession()
		{
			GameInstance->Shutdown();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
	} Session;

	AMetropiaCookingCustomerSpawner* Spawner = Session.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	UMeropiaCookingIngredientStockSubsystem* Stock =
		Session.GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>();
	if (!TestNotNull(TEXT("Ingredient stock subsystem exists"), Stock))
	{
		return false;
	}

	// 같은 액터 클래스를 사용하고 필요 재고로 주문 종류를 구분한다.
	FMetropiaCookingOrderDef Normal{};
	Normal.ItemActor = AMetropiaItemActor::StaticClass();
	Normal.PickRate = 1000000.0f;
	FMetropiaCookingOrderDef Meat = Normal;
	Meat.RequiredStock.Add(EMeropiaCookingIngredientType::Meat, 1);
	Meat.PickRate = 1.0f;
	FMetropiaCookingOrderDef Vegetable = Normal;
	Vegetable.RequiredStock.Add(EMeropiaCookingIngredientType::Vegetable, 1);
	Vegetable.PickRate = 1.0f;
	Spawner->CookingOrders = {Normal, Meat, Vegetable};
	FMetropiaCookingOrderDef Selected{};

	TestTrue(TEXT("Empty stock still provides a normal order"), Spawner->TryGetRandomOrder(Selected));
	TestTrue(TEXT("Empty stock selects normal"), Selected.RequiredStock.IsEmpty());

	Stock->AddStock(EMeropiaCookingIngredientType::Meat, 1);
	bool bOnlyMeat = true;
	for (int32 Index = 0; Index < 100; ++Index)
	{
		bOnlyMeat &= Spawner->TryGetRandomOrder(Selected)
			&& Selected.RequiredStock.FindRef(EMeropiaCookingIngredientType::Meat) == 1;
	}
	TestTrue(TEXT("Available meat excludes normal even with a much higher normal weight"), bOnlyMeat);
	TestEqual(TEXT("Selecting orders does not consume physical stock"), Stock->GetStockCount(EMeropiaCookingIngredientType::Meat), 1);

	// 아직 서빙하지 않은 손님에게 배정된 재고는 새 주문에 중복 배정하지 않는다.
	AMetropiaCookingCustomerCharacter* Customer = Session.World->SpawnActor<AMetropiaCookingCustomerCharacter>();
	Customer->SetOrder(Meat);
	Spawner->SpawnedCustomers.Add(Customer);
	TestTrue(TEXT("Reserved meat still permits a fallback order"), Spawner->TryGetRandomOrder(Selected));
	TestTrue(TEXT("Fully reserved stock selects normal"), Selected.RequiredStock.IsEmpty());

	Stock->AddStock(EMeropiaCookingIngredientType::Vegetable, 1);
	TestTrue(TEXT("Another available ingredient permits a stock order"), Spawner->TryGetRandomOrder(Selected));
	TestEqual(TEXT("Reserved meat does not block available vegetable"),
		Selected.RequiredStock.FindRef(EMeropiaCookingIngredientType::Vegetable), 1);

	// 폴백 가중치가 0이어도 재료 소진 시 기존 폴백 동작을 유지한다.
	Spawner->CookingOrders[0].PickRate = 0.0f;
	Stock->TryConsumeStock(EMeropiaCookingIngredientType::Vegetable);
	TestTrue(TEXT("Normal remains the fallback with zero weight"), Spawner->TryGetRandomOrder(Selected));
	TestTrue(TEXT("Zero-weight fallback selects normal"), Selected.RequiredStock.IsEmpty());

	Customer->SetState(EMetropiaCookingCustomerState::Served);
	TestTrue(TEXT("Served customers no longer reserve ingredients"), Spawner->TryGetRandomOrder(Selected));
	TestEqual(TEXT("Meat becomes eligible after outstanding demand is released"),
		Selected.RequiredStock.FindRef(EMeropiaCookingIngredientType::Meat), 1);

	Stock->TryConsumeStock(EMeropiaCookingIngredientType::Meat);
	Spawner->CookingOrders.RemoveAt(0);
	TestFalse(TEXT("No stock and no normal fallback reports no available order"), Spawner->TryGetRandomOrder(Selected));
	return true;
}

#endif
