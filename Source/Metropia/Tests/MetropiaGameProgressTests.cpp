#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Metropia/Actor/Cooking/CookingLevelChangeVolumeActor.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Metropia/UI/Cooking/CookingMoneyWidget.h"
#include "Metropia/UI/Cooking/MetropiaCookingResultWidget.h"
#include "Metropia/UI/Overlay/OptionMenu/MetropiaOptionButton.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Metropia/Actor/Cooking/MetropiaCookingShutterActor.h"
#include "UObject/UnrealType.h"

namespace MetropiaGameProgressTests
{
struct FScopedSession
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	UWorld* World = nullptr;
	AMeropiaCookingGameMode* GameMode = nullptr;
	APlayerController* PlayerController = nullptr;
	UMetropiaGameProgressSubsystem* Progress = nullptr;

	FScopedSession()
	{
		GameInstance->InitializeStandalone();
		World = GameInstance->GetWorld();
		Progress = GameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>();
		ConfigureWorld(AMeropiaCookingGameMode::StaticClass());
	}

	~FScopedSession()
	{
		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	void ConfigureWorld(TSubclassOf<AGameModeBase> ModeClass)
	{
		World->GetWorldSettings()->DefaultGameMode = ModeClass;
		World->SetGameMode(FURL());
		GameMode = Cast<AMeropiaCookingGameMode>(World->GetAuthGameMode());
		PlayerController = World->SpawnActor<APlayerController>();
		PlayerController->SetAsLocalPlayerController();
		ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
		LocalPlayer->PlayerController = PlayerController;
		PlayerController->Player = LocalPlayer;
		World->AddController(PlayerController);
	}

	void ChangeWorld(TSubclassOf<AGameModeBase> ModeClass)
	{
		// 게임 인스턴스는 유지한 채 월드와 게임모드를 교체해 레벨 왕복을 재현한다.
		World->DestroyWorld(false);
		World = UWorld::CreateWorld(EWorldType::Game, false);
		World->SetGameInstance(GameInstance);
		GameInstance->GetWorldContext()->SetCurrentWorld(World);
		ConfigureWorld(ModeClass);
	}

	UMetropiaCookingResultWidget* CreateResult(UButton*& OutButton)
	{
		UMetropiaCookingResultWidget* Result =
			CreateWidget<UMetropiaCookingResultWidget>(PlayerController, UMetropiaCookingResultWidget::StaticClass());
		OutButton = Result->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ExitButton"));
		Result->WidgetTree->RootWidget = OutButton;
		// ExitButton은 UMetropiaOptionButton이고 결과창은 그 안의 Button 클릭에 연결한다.
		UMetropiaOptionButton* OptionButton =
			CreateWidget<UMetropiaOptionButton>(PlayerController, UMetropiaOptionButton::StaticClass());
		FindFProperty<FObjectPropertyBase>(OptionButton->GetClass(), TEXT("Button"))
			->SetObjectPropertyValue_InContainer(OptionButton, OutButton);
		FindFProperty<FObjectPropertyBase>(Result->GetClass(), TEXT("ExitButton"))
			->SetObjectPropertyValue_InContainer(Result, OptionButton);
		// 실제 위젯 생성 경로에서 버튼 클릭 델리게이트를 연결한다.
		Result->TakeWidget();
		return Result;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaGameProgressPersistenceTest,
	"Metropia.Cooking.GameProgress.MoneyPersistsAcrossCookingBattleCookingAndUpdatesHud",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaGameProgressPersistenceTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	TestNotNull(TEXT("Game progress subsystem is initialized"), Fixture.Progress);
	TestNotNull(TEXT("Cooking game mode is initialized"), Fixture.GameMode);
	if (!Fixture.Progress || !Fixture.GameMode)
	{
		return false;
	}
	Fixture.GameMode->SetMoney(8000);
	Fixture.ChangeWorld(AGameModeBase::StaticClass());
	TestEqual(TEXT("Money survives the battle world"), Fixture.Progress->GetMoney(), 8000);
	Fixture.ChangeWorld(AMeropiaCookingGameMode::StaticClass());
	TestEqual(TEXT("Recreated cooking game mode reads cumulative money"), Fixture.GameMode->GetMoney(), 8000);

	UCookingMoneyWidget* MoneyWidget =
		CreateWidget<UCookingMoneyWidget>(Fixture.PlayerController, UCookingMoneyWidget::StaticClass());
	UTextBlock* MoneyText = MoneyWidget->WidgetTree->ConstructWidget<UTextBlock>();
	MoneyWidget->WidgetTree->RootWidget = MoneyText;
	FindFProperty<FObjectPropertyBase>(MoneyWidget->GetClass(), TEXT("MoneyText"))
		->SetObjectPropertyValue_InContainer(MoneyWidget, MoneyText);
	TSharedRef<SWidget> MoneySlate = MoneyWidget->TakeWidget();
	TestEqual(TEXT("HUD starts with the restored cumulative money"),
		MoneyText->GetText().ToString(), FText::AsNumber(8000).ToString());
	const int32 RoundStartMoney = Fixture.GameMode->GetMoney();
	Fixture.GameMode->SetMoney(Fixture.GameMode->GetMoney() + 2500);
	TestEqual(TEXT("Sales accumulate after returning to cooking"), Fixture.Progress->GetMoney(), 10500);
	TestEqual(TEXT("Existing money delegate updates the HUD"),
		MoneyText->GetText().ToString(), FText::AsNumber(10500).ToString());
	TestEqual(TEXT("Round earnings exclude previous business rounds"),
		Fixture.GameMode->GetMoney() - RoundStartMoney, 2500);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaGameProgressCompletionTest,
	"Metropia.Cooking.GameProgress.CompletesOnlyOnResultExitAtOrAboveTargetAndBroadcastsOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaGameProgressCompletionTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	UButton* ExitButton = nullptr;
	UMetropiaCookingResultWidget* Result = Fixture.CreateResult(ExitButton);
	// 전달받은 누적 돈을 기존 점수 함수에 기록해 실제 델리게이트 호출 횟수와 인자를 검증한다.
	Result->OnGameCompleted.AddDynamic(Fixture.GameMode, &AMeropiaCookingGameMode::AddScore);
	// 벽 교체가 미처리면 차감 뒤 잔액으로 판정하므로 완료 목표에 벽 교체 비용을 더한 값이 기준이다.
	const int32 Target = Fixture.GameMode->GetCompletionTargetMoney() + Fixture.GameMode->GetAdditionalTargetMoney();
	Fixture.GameMode->SetMoney(Target + 1);
	ExitButton->OnClicked.Broadcast();
	TestFalse(TEXT("Hidden result cannot complete the game"), Fixture.Progress->IsGameCompleted());
	Fixture.GameMode->SetMoney(Target - 1);
	Result->Show();
	ExitButton->OnClicked.Broadcast();
	TestFalse(TEXT("Money below target does not complete the game"), Fixture.Progress->IsGameCompleted());
	TestEqual(TEXT("Unmet target never broadcasts completion"), Fixture.GameMode->GetScore(), 0);
	Fixture.GameMode->SetMoney(Target);
	Result->Show();
	TestFalse(TEXT("Reaching target still waits for the exit button"), Fixture.Progress->IsGameCompleted());
	ExitButton->OnClicked.Broadcast();
	TestTrue(TEXT("Business exit commits completion at target"), Fixture.Progress->IsGameCompleted());
	TestEqual(TEXT("Completion delegate passes cumulative money once"), Fixture.GameMode->GetScore(), Target);
	ExitButton->OnClicked.Broadcast();
	Result->Show();
	ExitButton->OnClicked.Broadcast();
	TestEqual(TEXT("Duplicate clicks and reopened results cannot broadcast twice"),
		Fixture.GameMode->GetScore(), Target);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaGameProgressBusinessExitTest,
	"Metropia.Cooking.GameProgress.ExitButtonNotifiesPresenterAndStillBroadcastsCompletion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaGameProgressBusinessExitTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	UButton* ExitButton = nullptr;
	UMetropiaCookingResultWidget* Result = Fixture.CreateResult(ExitButton);
	AMetropiaCookingCustomerSpawner* Spawner = Fixture.World->SpawnActor<AMetropiaCookingCustomerSpawner>();
	AMetropiaCookingShutterActor* Shutter = Fixture.World->SpawnActor<AMetropiaCookingShutterActor>();
	Shutter->SetShutterActive(false);
	Spawner->ShutterActors.Add(Shutter);

	// 스포너가 결과창의 영업 종료 알림을 구독한 상태를 재현한다. 셔터 활성화는 시퀀스 이벤트가 담당한다.
	FScriptDelegate Presenter;
	Presenter.BindUFunction(Spawner, TEXT("HandleResultExit"));
	Result->OnCookingExit.Add(Presenter);

	// 벽 교체가 미처리면 차감 뒤 잔액으로 판정하므로 완료 목표에 벽 교체 비용을 더한 값이 기준이다.
	const int32 Target = Fixture.GameMode->GetCompletionTargetMoney() + Fixture.GameMode->GetAdditionalTargetMoney();
	Fixture.GameMode->SetMoney(Target - 1);
	Result->Show();
	ExitButton->OnClicked.Broadcast();
	TestFalse(TEXT("Missing sequence does not activate shutters without an event"), Shutter->IsShutterActive());
	TestFalse(TEXT("Unmet completion target does not enter completion pending"), Spawner->IsGameClearPending());
	TestEqual(TEXT("Unmet target keeps the money"), Fixture.GameMode->GetMoney(), Target - 1);

	// 목표를 넘긴 영업 종료는 완료로 확정되지만, 셔터는 켜지지 않고 소지금도 완료 연출이 끝날 때까지 유지된다.
	Shutter->SetShutterActive(false);
	Fixture.GameMode->SetMoney(Target + 1);
	Result->Show();
	ExitButton->OnClicked.Broadcast();
	TestTrue(TEXT("Completion exit is committed"), Fixture.Progress->IsGameCompleted());
	TestTrue(TEXT("Completion exit makes the spawner wait for the completion sequence"), Spawner->IsGameClearPending());
	TestFalse(TEXT("Completion exit keeps the shutter inactive"), Shutter->IsShutterActive());
	TestEqual(TEXT("Completion exit keeps the money until the sequence ends"), Fixture.GameMode->GetMoney(), Target + 1);

	// 완료 대기 중에는 영업을 시작할 수 없다.
	Spawner->StartSpawning();
	TestFalse(TEXT("Pending completion blocks a new business round"), Spawner->IsRoundActive());

	// 상호작용으로 연출을 재생한다. 시퀀스가 없으면 바로 마무리되어 진행 정보가 초기화된다.
	Spawner->StartGameClearSequence();
	TestFalse(TEXT("Finished completion is no longer pending"), Spawner->IsGameClearPending());
	TestFalse(TEXT("Finished completion resets the game progress"), Fixture.Progress->IsGameCompleted());
	TestEqual(TEXT("Finished completion resets the money"), Fixture.GameMode->GetMoney(), 0);
	TestFalse(TEXT("Finished completion keeps the shutter inactive"), Shutter->IsShutterActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaGameProgressResetTest,
	"Metropia.Cooking.GameProgress.CompletionPersistsAcrossWorldsUntilNewGameReset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaGameProgressResetTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	const int32 Target = Fixture.GameMode->GetCompletionTargetMoney() + Fixture.GameMode->GetAdditionalTargetMoney();
	Fixture.GameMode->SetMoney(Target + 1);
	TestFalse(TEXT("Invalid negative target cannot complete the game"), Fixture.Progress->TryCompleteGame(-1));
	TestTrue(TEXT("First completion succeeds"), Fixture.GameMode->TryCompleteGameAfterBusiness());
	Fixture.ChangeWorld(AGameModeBase::StaticClass());
	Fixture.ChangeWorld(AMeropiaCookingGameMode::StaticClass());
	TestTrue(TEXT("Completion remains committed across level changes"), Fixture.Progress->IsGameCompleted());
	TestFalse(TEXT("A recreated game mode cannot complete the same game twice"),
		Fixture.GameMode->TryCompleteGameAfterBusiness());
	TestEqual(TEXT("Completion keeps the money until the completion sequence ends"),
		Fixture.GameMode->GetMoney(), Target + 1);
	Fixture.GameMode->FinishGameCompletion();
	TestEqual(TEXT("New game clears cumulative money"), Fixture.GameMode->GetMoney(), 0);
	TestFalse(TEXT("New game clears completion"), Fixture.Progress->IsGameCompleted());
	Fixture.GameMode->SetMoney(Target + 1);
	TestTrue(TEXT("A new game can complete again"), Fixture.GameMode->TryCompleteGameAfterBusiness());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingItemSalesTest,
	"Metropia.Cooking.Result.ItemSalesAccumulateActualPricesAndReset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingItemSalesTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	Fixture.GameMode->RecordItemSale(TEXT("food_001"), 1000);
	Fixture.GameMode->RecordItemSale(TEXT("food_001"), 1500);
	Fixture.GameMode->RecordItemSale(TEXT("food_002"), 0);
	Fixture.GameMode->RecordItemSale(NAME_None, 9999);
	const TArray<FMetropiaCookingItemSales>& Sales = Fixture.GameMode->GetItemSales();
	TestEqual(TEXT("Two food types are recorded"), Sales.Num(), 2);
	if (Sales.Num() == 2)
	{
		TestEqual(TEXT("Repeated sales increment count"), Sales[0].SoldCount, 2);
		TestEqual(TEXT("Actual prices are accumulated"), Sales[0].EarnedMoney, 2500);
		TestEqual(TEXT("Free successful orders count as sold"), Sales[1].SoldCount, 1);
		TestEqual(TEXT("Free orders earn zero"), Sales[1].EarnedMoney, 0);
	}
	Fixture.GameMode->ResetItemSales({});
	TestTrue(TEXT("Next round clears previous sales"), Fixture.GameMode->GetItemSales().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingResultSalesTextTest,
	"Metropia.Cooking.Result.ShowsItemCountsRevenueAndFinalTotal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingResultSalesTextTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	UMetropiaCookingResultWidget* Result =
		CreateWidget<UMetropiaCookingResultWidget>(Fixture.PlayerController, UMetropiaCookingResultWidget::StaticClass());
	auto BindText = [Result](FName Name)
	{
		UTextBlock* Text = Result->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		FindFProperty<FObjectPropertyBase>(Result->GetClass(), Name)->SetObjectPropertyValue_InContainer(Result, Text);
		return Text;
	};
	UTextBlock* TotalText = BindText(TEXT("TotalEarnMoneyText"));
	UTextBlock* NormalText = BindText(TEXT("NormalKimbapSalesText"));
	UTextBlock* MeatText = BindText(TEXT("MeatKimbapSalesText"));
	FSlateFontInfo DesignerFont = NormalText->GetFont();
	DesignerFont.Size = 32;
	NormalText->SetFont(DesignerFont);
	NormalText->SetAutoWrapText(false);

	TArray<FMetropiaCookingItemSales> Sales;
	FMetropiaCookingItemSales& Sold = Sales.AddDefaulted_GetRef();
	Sold.ItemId = TEXT("kimbap_Normal");
	Sold.DisplayName = FText::FromString(TEXT("기본 김밥"));
	Sold.SoldCount = 2;
	Sold.EarnedMoney = 2500;
	Result->SetItemSales(Sales);
	Result->SetTotalEarnMoney(2500);
	TestEqual(TEXT("Sold menu has its own text"),
		NormalText->GetText().ToString(), FText::Format(
			FText::FromString(TEXT("기본 김밥 : {0}개 / {1}원")), FText::AsNumber(2), FText::AsNumber(2500)).ToString());
	TestEqual(TEXT("Unsold menu has its own zero count text"),
		MeatText->GetText().ToString(), FString(TEXT("고기 김밥 : 0개 / 0원")));
	TestEqual(TEXT("Final revenue has its own text"),
		TotalText->GetText().ToString(), FText::Format(
			FText::FromString(TEXT("최종 매출 : {0}원")), FText::AsNumber(2500)).ToString());
	TestEqual(TEXT("Designer font size is preserved"), NormalText->GetFont().Size, 32.f);
	TestFalse(TEXT("Designer wrapping setting is preserved"), NormalText->GetAutoWrapText());
	Result->SetItemSales({});
	Result->SetTotalEarnMoney(0);
	TestEqual(TEXT("Reusing the result resets each item row"),
		NormalText->GetText().ToString(), FString(TEXT("기본 김밥 : 0개 / 0원")));
	TestEqual(TEXT("Reusing the result resets final revenue"),
		TotalText->GetText().ToString(), FString(TEXT("최종 매출 : 0원")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingResultBlueprintSalesTest,
	"Metropia.Cooking.Result.ExistingBlueprintShowsSales",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingResultBlueprintSalesTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	UClass* WidgetClass = LoadClass<UMetropiaCookingResultWidget>(nullptr,
		TEXT("/Game/Blueprints/UI/Cooking/WBP_CookingResultWidget.WBP_CookingResultWidget_C"));
	if (!TestNotNull(TEXT("Existing result blueprint loads"), WidgetClass))
	{
		return false;
	}
	UMetropiaCookingResultWidget* Result = CreateWidget<UMetropiaCookingResultWidget>(Fixture.PlayerController, WidgetClass);
	Result->TakeWidget();
	const FName TextNames[] = {
		TEXT("NormalKimbapSalesText"), TEXT("MeatKimbapSalesText"), TEXT("VegetableKimbapSalesText"),
		TEXT("VegetableMeatKimbapSalesText"), TEXT("EctoplasmKimbapSalesText"), TEXT("MeatEctoplasmKimbapSalesText")
	};
	const FName ItemIds[] = {
		TEXT("kimbap_Normal"), TEXT("kimbap_Meat"), TEXT("kimbap_Vegetable"),
		TEXT("kimbap_VegetableMeat"), TEXT("kimbap_Ectoplasm"), TEXT("kimbap_MeatEctoplasm")
	};
	TArray<FMetropiaCookingItemSales> Sales;
	// 실적 배열을 역순으로 전달해 위젯이 순서가 아닌 아이템 식별자로 연결되는지 확인한다.
	for (int32 Index = 5; Index >= 0; --Index)
	{
		FMetropiaCookingItemSales& Row = Sales.AddDefaulted_GetRef();
		Row.ItemId = ItemIds[Index];
		Row.DisplayName = FText::FromString(TEXT("김밥"));
		Row.SoldCount = Index + 1;
		Row.EarnedMoney = (Index + 1) * 1000;
	}
	Result->SetItemSales(Sales);
	Result->SetTotalEarnMoney(21000);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		UTextBlock* Text = Cast<UTextBlock>(Result->WidgetTree->FindWidget(TextNames[Index]));
		if (!TestNotNull(TEXT("Each sales row exists in the designer"), Text))
		{
			continue;
		}
		FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Result->GetClass(), TextNames[Index]);
		TestTrue(TEXT("Each sales row is exposed to blueprint"), Property && Property->HasAnyPropertyFlags(CPF_BlueprintVisible));
		TestTrue(TEXT("Each sales row is bound to the native property"),
			Property && Property->GetObjectPropertyValue_InContainer(Result) == Text);
		TestEqual(TEXT("Each sales row uses its matching item ID"), Text->GetText().ToString(),
			FText::Format(FText::FromString(TEXT("김밥 : {0}개 / {1}원")),
				FText::AsNumber(Index + 1), FText::AsNumber((Index + 1) * 1000)).ToString());
	}
	UTextBlock* TotalText = Cast<UTextBlock>(Result->WidgetTree->FindWidget(TEXT("TotalEarnMoneyText")));
	if (!TestNotNull(TEXT("Final revenue text exists"), TotalText))
	{
		return false;
	}
	TestTrue(TEXT("Final revenue is a separate line"), TotalText->GetText().ToString().StartsWith(TEXT("최종 매출 : ")));
	TestFalse(TEXT("Final revenue contains no item rows"), TotalText->GetText().ToString().Contains(FString::Chr(10)));
	UPanelWidget* Panel = TotalText->GetParent();
	if (TestNotNull(TEXT("Final revenue has a layout parent"), Panel))
	{
		UWidget* LastSales = Result->WidgetTree->FindWidget(TextNames[5]);
		TestTrue(TEXT("Final revenue is below all item rows"),
			Panel->GetChildIndex(TotalText) > Panel->GetChildIndex(LastSales));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingVisitRoutingTest,
	"Metropia.Cooking.LevelChange.VisitRoutingPersistsAcrossWorldsAndResets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingVisitRoutingTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	TestEqual(TEXT("A new session has no cooking visits"), Fixture.Progress->GetCookingLevelVisitCount(), 0);
	TestFalse(TEXT("No visit is not the first visit"), Fixture.Progress->IsFirstCookingLevelVisit());
	Fixture.World->InitializeActorsForPlay(FURL());
	Fixture.GameMode->StartPlay();
	TestEqual(TEXT("Cooking game mode records its first visit"), Fixture.Progress->GetCookingLevelVisitCount(), 1);
	ACookingLevelChangeVolumeActor* Volume = Fixture.World->SpawnActor<ACookingLevelChangeVolumeActor>();
	ACookingLevelChangeVolumeActor* OtherVolume = Fixture.World->SpawnActor<ACookingLevelChangeVolumeActor>();
	const FString FirstLevel = TEXT("/Game/Levels/DungeonTest.DungeonTest");
	const FString LaterLevel = TEXT("/Game/Levels/DungeonTest_Stair.DungeonTest_Stair");
	TestEqual(TEXT("First visit selects DungeonTest"), Volume->GetTargetLevel().ToString(), FirstLevel);
	TestEqual(TEXT("Multiple volumes share the same visit"), OtherVolume->GetTargetLevel().ToString(), FirstLevel);
	TestEqual(TEXT("Volumes never increment the visit count"), Fixture.Progress->GetCookingLevelVisitCount(), 1);
	Fixture.ChangeWorld(AGameModeBase::StaticClass());
	TestEqual(TEXT("Battle world preserves the visit count"), Fixture.Progress->GetCookingLevelVisitCount(), 1);
	Fixture.ChangeWorld(AMeropiaCookingGameMode::StaticClass());
	Fixture.World->InitializeActorsForPlay(FURL());
	Fixture.GameMode->StartPlay();
	Volume = Fixture.World->SpawnActor<ACookingLevelChangeVolumeActor>();
	TestEqual(TEXT("Returning to cooking records the second visit"), Fixture.Progress->GetCookingLevelVisitCount(), 2);
	TestEqual(TEXT("Second visit selects DungeonTest_Stair"), Volume->GetTargetLevel().ToString(), LaterLevel);
	Fixture.Progress->ResetProgress();
	TestEqual(TEXT("New game resets visits"), Fixture.Progress->GetCookingLevelVisitCount(), 0);
	TestTrue(TEXT("Travel waits until cooking entry has been recorded"), Volume->GetTargetLevel().IsNull());
	Fixture.ChangeWorld(AGameModeBase::StaticClass());
	Fixture.ChangeWorld(AMeropiaCookingGameMode::StaticClass());
	Fixture.World->InitializeActorsForPlay(FURL());
	Fixture.GameMode->StartPlay();
	Volume = Fixture.World->SpawnActor<ACookingLevelChangeVolumeActor>();
	TestEqual(TEXT("New game returns to the first route"), Volume->GetTargetLevel().ToString(), FirstLevel);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingVolumeOverlapTest,
	"Metropia.Cooking.LevelChange.OnlyPlayerOverlapTravelsAndDuplicateEventsAreIgnored",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingVolumeOverlapTest::RunTest(const FString& Parameters)
{
	MetropiaGameProgressTests::FScopedSession Fixture;
	Fixture.Progress->RegisterCookingLevelVisit();
	ACookingLevelChangeVolumeActor* Volume = Fixture.World->SpawnActor<ACookingLevelChangeVolumeActor>();
	Volume->DispatchBeginPlay();
	UBoxComponent* Box = Cast<UBoxComponent>(Volume->GetRootComponent());
	TestNotNull(TEXT("Volume uses a box trigger"), Box);
	if (!Box)
	{
		return false;
	}
	FWorldContext& Context = GEngine->GetWorldContextFromWorldChecked(Fixture.World);
	APawn* Pawn = Fixture.World->SpawnActor<APawn>();
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	TestTrue(TEXT("Non-player pawn cannot request travel"), Context.TravelURL.IsEmpty());
	Fixture.PlayerController->PlayerState = Fixture.World->SpawnActor<APlayerState>();
	Fixture.PlayerController->Possess(Pawn);
	TestTrue(TEXT("Test pawn is player controlled"), Pawn->IsPlayerControlled());
	FindFProperty<FSoftObjectProperty>(Volume->GetClass(), TEXT("FirstVisitLevel"))
		->SetPropertyValue_InContainer(Volume, FSoftObjectPtr());
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	TestTrue(TEXT("Unset target cannot request travel"), Context.TravelURL.IsEmpty());
	FindFProperty<FSoftObjectProperty>(Volume->GetClass(), TEXT("FirstVisitLevel"))
		->SetPropertyValue_InContainer(Volume, FSoftObjectPtr(FSoftObjectPath(TEXT("/Game/Levels/DungeonTest.DungeonTest"))));
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	TestEqual(TEXT("Player overlap requests the selected map"), Context.TravelURL, FString(TEXT("/Game/Levels/DungeonTest")));
	Context.TravelURL.Reset();
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	TestTrue(TEXT("Duplicate overlap cannot request a second travel"), Context.TravelURL.IsEmpty());
	TestEqual(TEXT("Overlap never changes the visit count"), Fixture.Progress->GetCookingLevelVisitCount(), 1);
	return true;
}
#endif
