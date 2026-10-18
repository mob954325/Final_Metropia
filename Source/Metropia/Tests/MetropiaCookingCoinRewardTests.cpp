#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Cooking/MetropiaCookingRewardCoin.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Components/Cooking/MetropiaCookingCoinRewardComponent.h"
#include "Metropia/Components/Cooking/MetropiaCookingCoinAbsorberComponent.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "UObject/UnrealType.h"

namespace MetropiaCoinRewardTests
{
struct FSession
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	UWorld* World = nullptr;
	AMeropiaCookingGameMode* GameMode = nullptr;
	ATargetPoint* Player = nullptr;
	UMetropiaCookingCoinRewardComponent* Rewards = nullptr;
	UMetropiaCookingCoinAbsorberComponent* Absorber = nullptr;

	FSession()
	{
		GameInstance->InitializeStandalone();
		World = GameInstance->GetWorld();
		World->GetWorldSettings()->DefaultGameMode = AMeropiaCookingGameMode::StaticClass();
		World->SetGameMode(FURL());
		World->InitializeActorsForPlay(FURL());
		GameMode = World->GetAuthGameMode<AMeropiaCookingGameMode>();
		Rewards = GameMode->CoinRewardComponent;
		Player = World->SpawnActor<ATargetPoint>(FVector(600, 0, 96), FRotator::ZeroRotator);
		Absorber = NewObject<UMetropiaCookingCoinAbsorberComponent>(Player);
		Player->AddInstanceComponent(Absorber);
		Absorber->RegisterComponent();
		GameMode->SetMoney(500);
	}
	~FSession()
	{
		Rewards->FlushPendingRewards();
		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}
	TArray<AMetropiaCookingRewardCoin*> Coins() const
	{
		TArray<AMetropiaCookingRewardCoin*> Result;
		for (TActorIterator<AMetropiaCookingRewardCoin> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsActorBeingDestroyed())
			{
				It->DispatchBeginPlay();
				Result.Add(*It);
			}
		}
		return Result;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardCountRangeTest,
	"Metropia.Cooking.CoinReward.CustomerCountRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardCountRangeTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	AMetropiaCookingCustomerCharacter* Customer = Fixture.World->SpawnActor<AMetropiaCookingCustomerCharacter>();
	Customer->MinCoinCount = 4;
	Customer->MaxCoinCount = 4;
	TestEqual(TEXT("Equal limits produce fixed count"), Customer->GetRandomRewardCoinCount(), 4);
	Customer->MinCoinCount = 7;
	Customer->MaxCoinCount = 2;
	for (int32 Index = 0; Index < 64; ++Index)
	{
		const int32 Count = Customer->GetRandomRewardCoinCount();
		TestTrue(TEXT("Inverted limits are sorted and inclusive"), Count >= 2 && Count <= 7);
	}
	Customer->MinCoinCount = -20;
	Customer->MaxCoinCount = -1;
	TestEqual(TEXT("Negative limits disable visual coins"), Customer->GetRandomRewardCoinCount(), 0);
	Customer->MinCoinCount = 201;
	Customer->MaxCoinCount = MAX_int32;
	TestEqual(TEXT("Excessive count is capped"), Customer->GetRandomRewardCoinCount(), 200);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardArrivalTest,
	"Metropia.Cooking.CoinReward.GroundThenMovingPlayerArrivalPaysExactlyOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardArrivalTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	TestEqual(TEXT("Three reward coins spawn"), Fixture.Rewards->SpawnSaleReward(101, 3, FVector(0, 0, 200), Fixture.Player), 3);
	TestEqual(TEXT("Money is not paid at spawn"), Fixture.GameMode->GetMoney(), 500);
	TestEqual(TEXT("Sale amount is pending"), Fixture.Rewards->GetPendingRewardMoney(), 101);
	AStaticMeshActor* Floor = Fixture.World->SpawnActor<AStaticMeshActor>();
	int32 ExpectedMoney = 500;
	bool bFirstCoin = true;
	for (AMetropiaCookingRewardCoin* Coin : Fixture.Coins())
	{
		Coin->GroundDelay = 0.1f;
		Coin->AttractionDuration = 0.5f;
		Coin->Tick(0.2f);
		TestTrue(TEXT("No attraction before ground collision"), Coin->State == EMetropiaCookingRewardCoinState::Falling);
		FHitResult Hit;
		Hit.ImpactNormal = FVector::ForwardVector;
		Coin->CoinMesh->OnComponentHit.Broadcast(Coin->CoinMesh, Floor, Floor->GetStaticMeshComponent(), FVector::ZeroVector, Hit);
		TestTrue(TEXT("Wall cannot trigger attraction"), Coin->State == EMetropiaCookingRewardCoinState::Falling);
		Hit.ImpactNormal = FVector::UpVector;
		Coin->CoinMesh->OnComponentHit.Broadcast(Coin->CoinMesh, Floor, Floor->GetStaticMeshComponent(), FVector::ZeroVector, Hit);
		Coin->Tick(0.05f);
		TestTrue(TEXT("Wait after ground impact"), Coin->State == EMetropiaCookingRewardCoinState::Waiting);
		Coin->Tick(0.06f);
		TestFalse(TEXT("Physics disabled for Bezier flight"), Coin->CoinMesh->IsSimulatingPhysics());
		TestEqual(TEXT("No payment before arrival"), Fixture.GameMode->GetMoney(), ExpectedMoney);
		Fixture.Player->SetActorLocation(Fixture.Player->GetActorLocation() + FVector(80, 50, 0));
		const FVector Destination = Fixture.Absorber->GetAttractionLocation();
		TestEqual(TEXT("Coins carry no divided sale amount before arrival"), Coin->Value, 0);
		ExpectedMoney = 601;
		Coin->Tick(0.6f);
		TestTrue(TEXT("Coin reaches moved player"), Coin->GetActorLocation().Equals(Destination, 0.01f));
		TestEqual(TEXT("First arrival pays full price and later arrivals pay nothing"), Fixture.GameMode->GetMoney(), ExpectedMoney);
		TestEqual(TEXT("Coin event receives only its actual payment"), Coin->Value, bFirstCoin ? 101 : 0);
		bFirstCoin = false;
		Coin->Tick(1.f);
		TestEqual(TEXT("Repeated completion cannot duplicate payment"), Fixture.GameMode->GetMoney(), ExpectedMoney);
	}
	TestEqual(TEXT("Whole sale is paid exactly once"), Fixture.GameMode->GetMoney(), 601);
	TestEqual(TEXT("All pending rewards settled"), Fixture.Rewards->GetPendingRewardMoney(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardAirborneTest,
	"Metropia.Cooking.CoinReward.AirborneDurationWithoutGroundContact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardAirborneTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	Fixture.Rewards->CoinClass = AMetropiaCookingRewardCoin::StaticClass();
	AStaticMeshActor* Floor = Fixture.World->SpawnActor<AStaticMeshActor>();
	int32 ExpectedMoney = 500;
	for (const float Duration : {0.4f, 0.6f, 0.f, -1.f})
	{
		Fixture.Rewards->SpawnSaleReward(10, 1, FVector(0, 0, 200), Fixture.Player);
		const TArray<AMetropiaCookingRewardCoin*> Coins = Fixture.Coins();
		if (!TestEqual(TEXT("One airborne coin spawns"), Coins.Num(), 1)) return false;
		AMetropiaCookingRewardCoin* Coin = Coins[0];
		Coin->bRequireGroundContact = false;
		Coin->AirborneDuration = Duration;
		Coin->GroundDelay = 10.f;
		Coin->AttractionDuration = 0.5f;
		if (Duration > 0.f)
		{
			Coin->Tick(0.2f);
			TestTrue(TEXT("Airborne coin waits for duration"), Coin->State == EMetropiaCookingRewardCoinState::Falling);
			TestTrue(TEXT("Physics continues before attraction"), Coin->CoinMesh->IsSimulatingPhysics());
			if (Duration == 0.4f)
			{
				FHitResult Hit;
				Hit.ImpactNormal = FVector::UpVector;
				Coin->CoinMesh->OnComponentHit.Broadcast(Coin->CoinMesh, Floor, Floor->GetStaticMeshComponent(), FVector::ZeroVector, Hit);
				TestTrue(TEXT("Ground contact does not reset airborne timer"), Coin->State == EMetropiaCookingRewardCoinState::Falling);
			}
		}
		Coin->Tick(Duration > 0.f ? Duration - 0.2f + 0.01f : 0.01f);
		TestTrue(TEXT("Attraction starts without requiring ground contact or GroundDelay"), Coin->State == EMetropiaCookingRewardCoinState::Attracting);
		TestFalse(TEXT("Physics stops during attraction"), Coin->CoinMesh->IsSimulatingPhysics());
		TestEqual(TEXT("No payment before airborne arrival"), Fixture.GameMode->GetMoney(), ExpectedMoney);
		Coin->Tick(0.6f);
		ExpectedMoney += 10;
		TestEqual(TEXT("Airborne arrival pays sale reward"), Fixture.GameMode->GetMoney(), ExpectedMoney);
		Coin->Tick(1.f);
		TestEqual(TEXT("Airborne reward cannot pay twice"), Fixture.GameMode->GetMoney(), ExpectedMoney);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardProgressCurveTest,
	"Metropia.Cooking.CoinReward.RuntimeFloatCurveControlsAttractionProgress",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardProgressCurveTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	Fixture.Rewards->CoinClass = AMetropiaCookingRewardCoin::StaticClass();
	Fixture.Rewards->SpawnSaleReward(10, 1, FVector(0, 0, 200), Fixture.Player);
	const TArray<AMetropiaCookingRewardCoin*> Coins = Fixture.Coins();
	if (!TestEqual(TEXT("One curve-driven coin spawns"), Coins.Num(), 1)) return false;
	AMetropiaCookingRewardCoin* Coin = Coins[0];
	Coin->bRequireGroundContact = false;
	Coin->AirborneDuration = 0.f;
	Coin->AttractionDuration = 1.f;
	Coin->ArcHeight = 0.f;
	Coin->ArcSideways = 0.f;
	FRichCurve* Curve = Coin->AttractionProgressCurve.GetRichCurve();
	Curve->AddKey(0.f, 0.f);
	Curve->AddKey(0.5f, 0.8f);
	Curve->AddKey(1.f, 0.4f);
	const FVector Start = Coin->GetActorLocation();
	const FVector Destination = Fixture.Absorber->GetAttractionLocation();
	Coin->Tick(0.5f);
	TestTrue(TEXT("Half duration uses curve progress rather than exponent"),
		Coin->GetActorLocation().Equals(FMath::Lerp(Start, Destination, 0.8f), 0.01f));
	TestEqual(TEXT("Curve progress does not pay before duration ends"), Fixture.GameMode->GetMoney(), 500);
	Coin->Tick(0.5f);
	TestTrue(TEXT("Arrival reaches target even if last curve key is not one"), Coin->GetActorLocation().Equals(Destination, 0.01f));
	TestEqual(TEXT("Curve-driven arrival pays reward"), Fixture.GameMode->GetMoney(), 510);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardFallbackTest,
	"Metropia.Cooking.CoinReward.FallbackAndFlushPreserveRevenue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardFallbackTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	TestEqual(TEXT("Zero count skips effect"), Fixture.Rewards->SpawnSaleReward(30, 0, FVector(0, 0, 200), Fixture.Player), 0);
	Fixture.Rewards->SpawnSaleReward(20, 3, FVector::ZeroVector, nullptr);
	Fixture.Rewards->CoinClass = nullptr;
	Fixture.Rewards->SpawnSaleReward(10, 3, FVector::ZeroVector, Fixture.Player);
	TestEqual(TEXT("Missing effect and target pay immediately"), Fixture.GameMode->GetMoney(), 560);
	Fixture.Rewards->CoinClass = AMetropiaCookingRewardCoin::StaticClass();
	Fixture.Rewards->SpawnSaleReward(101, 3, FVector(0, 0, 200), Fixture.Player);
	TArray<AMetropiaCookingRewardCoin*> Coins = Fixture.Coins();
	if (!TestEqual(TEXT("Fallback fixture has three coins"), Coins.Num(), 3)) return false;
	Coins[0]->Destroy();
	TestEqual(TEXT("Removing one coin waits for remaining coins"), Fixture.GameMode->GetMoney(), 560);
	TestEqual(TEXT("Full sale remains pending after partial loss"), Fixture.Rewards->GetPendingRewardMoney(), 101);
	Fixture.Player->Destroy();
	Coins[1]->Tick(0.1f);
	TestTrue(TEXT("Missing player removes effect"), Coins[1]->IsActorBeingDestroyed());
	Fixture.Rewards->FlushPendingRewards();
	TestEqual(TEXT("Round-end flush restores exact full revenue"), Fixture.GameMode->GetMoney(), 661);
	Coins[2]->Destroy();
	Fixture.Rewards->FlushPendingRewards();
	TestEqual(TEXT("Cleanup after flush cannot pay twice"), Fixture.GameMode->GetMoney(), 661);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaServingRewardIntegrationTest,
	"Metropia.Cooking.CoinReward.ServingSuccessOnlyAndDuplicateCompletion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaServingRewardIntegrationTest::RunTest(const FString& Parameters)
{
	for (int32 Scenario = 0; Scenario < 3; ++Scenario)
	{
		MetropiaCoinRewardTests::FSession Fixture;
		UClass* FoodClass = LoadClass<AMeropiaCookingItemActor>(nullptr,
			TEXT("/Game/Blueprints/Cooking/Items/BP_Food_NormalKimbap.BP_Food_NormalKimbap_C"));
		UClass* OtherFoodClass = LoadClass<AMeropiaCookingItemActor>(nullptr,
			TEXT("/Game/Blueprints/Cooking/Items/BP_Food_MeatKimbap.BP_Food_MeatKimbap_C"));
		if (!TestNotNull(TEXT("Normal food class loads"), FoodClass) || !TestNotNull(TEXT("Other food class loads"), OtherFoodClass)) return false;
		UDataTable* Catalog = NewObject<UDataTable>(Fixture.GameMode);
		Catalog->RowStruct = FInv_ItemCatalogRow::StaticStruct();
		FInv_ItemCatalogRow Row;
		Row.Price = 101;
		Catalog->AddRow(TEXT("kimbap_Normal"), Row);
		FindFProperty<FObjectPropertyBase>(Fixture.GameMode->GetClass(), TEXT("ItemCatalogDataTable"))->SetObjectPropertyValue_InContainer(Fixture.GameMode, Catalog);
		AMetropiaCookingCustomerCharacter* Customer = Fixture.World->SpawnActor<AMetropiaCookingCustomerCharacter>();
		AMeropiaCookingCustomerTableActor* Table = Fixture.World->SpawnActor<AMeropiaCookingCustomerTableActor>();
		Customer->MinCoinCount = Customer->MaxCoinCount = 3;
		FMetropiaCookingOrderDef Order;
		Order.ItemActor = Scenario == 0 ? OtherFoodClass : FoodClass;
		Customer->SetOrder(Order);
		Customer->SetAssignedTable(Table);
		Customer->SetState(EMetropiaCookingCustomerState::Waiting);
		Table->SetCustomer(Customer);
		Table->OnCustomerReached();
		UMeropiaCookingHeldItemComponent* Held = NewObject<UMeropiaCookingHeldItemComponent>(Fixture.Player);
		Fixture.Player->AddInstanceComponent(Held);
		Held->RegisterComponent();
		AMeropiaCookingItemActor* Food = Fixture.World->SpawnActor<AMeropiaCookingItemActor>(FoodClass);
		TestTrue(TEXT("Player picks food"), Held->TryPickUp(Food));
		TestTrue(TEXT("Customer accepts serving action"), Customer->TryServeHeldFood(Fixture.Player));
		if (Scenario == 2) Table->ClearCustomer();
		Table->CompleteServing(Food);
		if (Scenario == 1)
		{
			TestEqual(TEXT("Success creates configured count at customer"), Fixture.Coins().Num(), 3);
			TestEqual(TEXT("Success reserves full food price"), Fixture.Rewards->GetPendingRewardMoney(), 101);
			TestEqual(TEXT("Success does not immediately change money"), Fixture.GameMode->GetMoney(), 500);
			TestEqual(TEXT("Score still recorded on success"), Fixture.GameMode->GetScore(), 1);
			if (TestEqual(TEXT("One sales row"), Fixture.GameMode->GetItemSales().Num(), 1))
			{
				TestEqual(TEXT("Sales retain food price"), Fixture.GameMode->GetItemSales()[0].EarnedMoney, 101);
			}
			Table->CompleteServing(Food);
			TestEqual(TEXT("Duplicate completion spawns nothing"), Fixture.Coins().Num(), 3);
			Fixture.Rewards->FlushPendingRewards();
			TestEqual(TEXT("Exact sale amount paid"), Fixture.GameMode->GetMoney(), 601);
		}
		else
		{
			TestEqual(TEXT("Wrong food or cancellation has no coins"), Fixture.Coins().Num(), 0);
			TestEqual(TEXT("Wrong food or cancellation has no pending reward"), Fixture.Rewards->GetPendingRewardMoney(), 0);
			TestEqual(TEXT("Wrong food or cancellation has no money"), Fixture.GameMode->GetMoney(), 500);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardChaosGroundTest,
	"Metropia.Cooking.CoinReward.RealChaosGroundCollision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardChaosGroundTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	World->bShouldSimulatePhysics = true;
	World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay();
	AStaticMeshActor* Floor = World->SpawnActor<AStaticMeshActor>();
	Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Floor->SetActorScale3D(FVector(100, 100, 1));
	Floor->SetActorLocation(FVector(0, 0, -50));
	Floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
	ATargetPoint* Target = World->SpawnActor<ATargetPoint>(FVector(500, 0, 96), FRotator::ZeroRotator);
	AMetropiaCookingRewardCoin* Coin = World->SpawnActor<AMetropiaCookingRewardCoin>(FVector(0, 0, 120), FRotator::ZeroRotator);
	UMetropiaCookingCoinAbsorberComponent* Absorber = NewObject<UMetropiaCookingCoinAbsorberComponent>(Target);
	Target->AddInstanceComponent(Absorber);
	Absorber->RegisterComponent();
	Coin->InitializeReward(nullptr, FGuid::NewGuid(), Absorber);
	Coin->GroundDelay = 100.f;
	for (int32 Frame = 0; Frame < 240 && Coin->State == EMetropiaCookingRewardCoinState::Falling; ++Frame)
	{
		++GFrameCounter;
		World->Tick(LEVELTICK_All, 1.f / 60.f);
	}
	TestTrue(TEXT("Chaos detects actual ground collision"), Coin->State == EMetropiaCookingRewardCoinState::Waiting);
	World->EndPlay(EEndPlayReason::Quit);
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardRoundAndTravelTest,
	"Metropia.Cooking.CoinReward.RoundEndAndLevelExitFlushBeforeResult",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardRoundAndTravelTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	Fixture.Rewards->SpawnSaleReward(66, 2, FVector(0, 0, 200), Fixture.Player);
	AMetropiaCookingCustomerSpawner* Spawner = Fixture.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	FindFProperty<FFloatProperty>(Spawner->GetClass(), TEXT("SpawnDuration"))->SetPropertyValue_InContainer(Spawner, 0.f);
	Spawner->StartSpawning();
	TestEqual(TEXT("Round end pays pending money before result"), Fixture.GameMode->GetMoney(), 566);
	TestEqual(TEXT("Round end clears pending rewards"), Fixture.Rewards->GetPendingRewardMoney(), 0);
	Fixture.Rewards->SpawnSaleReward(44, 2, FVector(0, 0, 200), Fixture.Player);
	Fixture.GameMode->EndPlay(EEndPlayReason::LevelTransition);
	TestEqual(TEXT("Level transition settles pending money"), Fixture.GameMode->GetMoney(), 610);
	for (AMetropiaCookingRewardCoin* Coin : Fixture.Coins()) Coin->Destroy();
	TestEqual(TEXT("Late coin cleanup cannot duplicate travel payment"), Fixture.GameMode->GetMoney(), 610);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardIndependentOrdersTest,
	"Metropia.Cooking.CoinReward.FirstArrivalPaysEachOrderIndependently",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardIndependentOrdersTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	Fixture.Rewards->SpawnSaleReward(101, 3, FVector(0, 0, 200), Fixture.Player);
	TArray<AMetropiaCookingRewardCoin*> FirstOrder = Fixture.Coins();
	Fixture.Rewards->SpawnSaleReward(203, 2, FVector(300, 0, 200), Fixture.Player);
	TArray<AMetropiaCookingRewardCoin*> SecondOrder;
	for (AMetropiaCookingRewardCoin* Coin : Fixture.Coins())
	{
		if (!FirstOrder.Contains(Coin)) SecondOrder.Add(Coin);
	}
	if (!TestEqual(TEXT("First order has three visual coins"), FirstOrder.Num(), 3)
		|| !TestEqual(TEXT("Second order has two visual coins"), SecondOrder.Num(), 2)) return false;
	AStaticMeshActor* Floor = Fixture.World->SpawnActor<AStaticMeshActor>();
	auto Absorb = [Floor](AMetropiaCookingRewardCoin* Coin)
	{
		Coin->GroundDelay = 0.f;
		Coin->AttractionDuration = 0.01f;
		FHitResult Hit;
		Hit.ImpactNormal = FVector::UpVector;
		Coin->CoinMesh->OnComponentHit.Broadcast(Coin->CoinMesh, Floor, Floor->GetStaticMeshComponent(), FVector::ZeroVector, Hit);
		Coin->Tick(0.02f);
	};
	FirstOrder[0]->Destroy();
	TestEqual(TEXT("Partial removal cannot pay before first absorption"), Fixture.GameMode->GetMoney(), 500);
	Absorb(SecondOrder[1]);
	TestEqual(TEXT("Any coin of second order pays its full price"), Fixture.GameMode->GetMoney(), 703);
	TestEqual(TEXT("Only first order remains pending"), Fixture.Rewards->GetPendingRewardMoney(), 101);
	Absorb(FirstOrder[2]);
	TestEqual(TEXT("First order also pays full price on its first arrival"), Fixture.GameMode->GetMoney(), 804);
	Absorb(FirstOrder[1]);
	Absorb(SecondOrder[0]);
	Fixture.Rewards->FlushPendingRewards();
	TestEqual(TEXT("Remaining animations and flush cannot pay again"), Fixture.GameMode->GetMoney(), 804);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardAllCoinsRemovedTest,
	"Metropia.Cooking.CoinReward.AllCoinsRemovedAndMissingAbsorberSettleOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardAllCoinsRemovedTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	Fixture.Rewards->SpawnSaleReward(101, 2, FVector(0, 0, 200), Fixture.Player);
	TArray<AMetropiaCookingRewardCoin*> Coins = Fixture.Coins();
	if (!TestEqual(TEXT("Two coins were spawned"), Coins.Num(), 2)) return false;
	Coins[0]->Destroy();
	Coins[0]->ReleaseUnabsorbedReward();
	TestEqual(TEXT("Repeated removal of one coin cannot settle prematurely"), Fixture.GameMode->GetMoney(), 500);
	Coins[1]->Destroy();
	TestEqual(TEXT("Last removed coin settles full price once"), Fixture.GameMode->GetMoney(), 601);
	Coins[1]->ReleaseUnabsorbedReward();
	Fixture.Rewards->FlushPendingRewards();
	TestEqual(TEXT("Repeated removal after settlement has no payment"), Fixture.GameMode->GetMoney(), 601);
	Fixture.Absorber->DestroyComponent();
	TestEqual(TEXT("Target without absorber skips visuals"), Fixture.Rewards->SpawnSaleReward(55, 3, FVector::ZeroVector, Fixture.Player), 0);
	TestEqual(TEXT("Missing absorber preserves sale revenue"), Fixture.GameMode->GetMoney(), 656);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaPlayerAbsorberBlueprintTest,
	"Metropia.Cooking.CoinReward.CookingPlayerBlueprintInheritsAbsorber",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaPlayerAbsorberBlueprintTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<AMeropiaCookingLevelCharacter>(nullptr,
		TEXT("/Game/Blueprints/Character/BP_CookingCharacter.BP_CookingCharacter_C"));
	if (!TestNotNull(TEXT("Cooking player Blueprint loads"), PlayerClass)) return false;
	const AMeropiaCookingLevelCharacter* Defaults = PlayerClass->GetDefaultObject<AMeropiaCookingLevelCharacter>();
	TestNotNull(TEXT("Player automatically inherits absorber"), Defaults->CoinAbsorberComponent.Get());
	MetropiaCoinRewardTests::FSession Fixture;
	Fixture.Absorber->AttractionOffset = FVector(10, 20, 30);
	Fixture.Player->SetActorRotation(FRotator(0, 90, 0));
	Fixture.Player->SetActorScale3D(FVector(2, 2, 2));
	TestTrue(TEXT("Player owns editable local attraction point"), Fixture.Absorber->GetAttractionLocation().Equals(
		Fixture.Player->GetActorTransform().TransformPosition(FVector(10, 20, 30)), 0.01f));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaRewardSpawnsInsideCustomerTest,
	"Metropia.Cooking.CoinReward.SpawnsInsideCustomerCapsuleWithoutSkippingEffect",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMetropiaRewardSpawnsInsideCustomerTest::RunTest(const FString& Parameters)
{
	MetropiaCoinRewardTests::FSession Fixture;
	UClass* CustomerClass = LoadClass<AMetropiaCookingCustomerCharacter>(nullptr,
		TEXT("/Game/Blueprints/Character/BP_Crowd_L.BP_Crowd_L_C"));
	if (!TestNotNull(TEXT("CookingLevel customer Blueprint loads"), CustomerClass)) return false;
	AMetropiaCookingCustomerCharacter* Customer = Fixture.World->SpawnActor<AMetropiaCookingCustomerCharacter>(
		CustomerClass, FVector(658.f, -139.f, 90.25f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Customer spawned"), Customer)) return false;
	const FVector Origin = Customer->GetActorTransform().TransformPosition(Customer->CoinSpawnOffset);
	TestTrue(TEXT("Reward origin is inside customer body"), FVector::Dist(Origin, Customer->GetActorLocation()) < 42.f);
	TestEqual(TEXT("All configured coins spawn inside ignored customer collision"),
		Fixture.Rewards->SpawnSaleReward(3000, 10, Origin, Fixture.Player), 10);
	TArray<AMetropiaCookingRewardCoin*> Coins = Fixture.Coins();
	TestEqual(TEXT("Actual visual coins exist"), Coins.Num(), 10);
	TestEqual(TEXT("Spawn does not immediately pay sale price"), Fixture.GameMode->GetMoney(), 500);
	TestEqual(TEXT("Full sale waits for first absorption"), Fixture.Rewards->GetPendingRewardMoney(), 3000);
	for (AMetropiaCookingRewardCoin* Coin : Coins)
	{
		TestTrue(TEXT("Coin still uses Chaos physics"), Coin->CoinMesh->IsSimulatingPhysics());
		TestTrue(TEXT("Coin ignores customer Pawn bodies"), Coin->CoinMesh->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Ignore);
		TestTrue(TEXT("Coin keeps world collision enabled"), Coin->CoinMesh->GetCollisionResponseToChannel(ECC_WorldStatic) == ECR_Block);
	}
	return true;
}

#endif
