/*
* [261020] TableActors 배열 순서대로 테이블 표시 번호를 1부터 초기화
* @date 2026-10-20
*/

/*
* [260922] 손님 스폰 시작 시 지속 시간을 전달하는 델리게이트 호출 추가
* [260923] 새 손님을 주문 프레젠터에 등록
* [260923] 주문 위젯 컨트롤러 조회를 공용 함수로 정리
* [261005] 재고로 만들 수 있는 주문만 선택하고 불가능하면 무재고 주문으로 폴백
* [261006] 영업 종료 시 OnCustomerSpawnEndSignature 호출
* [261006] 미니게임 시작/종료 시 BGM_Cooking_After/BGM_Cooking_Before 전환
* [261013] 에디터 PIE 테스트용 bSkipFirstVisitRestriction 디버그 플래그 추가
* [261013] 라운드 시작/종료 시 플레이어 A/D 레인 이동 전환
* [261014] 스폰 간격을 SpawnDelayMin~Max 랜덤 딜레이로 변경, 손님 퇴장 후 스폰에도 딜레이 적용
* [261019] CustomerClass/SecondCustomerClass 중 SecondCustomerSpawnChance 확률로 손님 클래스를 랜덤 선택
* @date 2026-09-22
* @date 2026-09-23
* @date 2026-10-05
* @date 2026-10-06
* @date 2026-10-13
* @date 2026-10-14
* @date 2026-10-19
*/

#include "MetropiaCookingCustomerSpawner.h"

#include "MeropiaCookingCustomerTableActor.h"
#include "Components/SphereComponent.h"
#include "Engine/GameInstance.h"
#include "Components/SplineComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/BlockingVolume.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/AI/MetropiaCustomerAIController.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/Components/Cooking/MetropiaCookingCoinRewardComponent.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "Metropia/Components/UI/Cooking/Order/CookingOrderWidgetController.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/UI/Cooking/MetropiaCookingResultWidget.h"

AMetropiaCookingCustomerSpawner::AMetropiaCookingCustomerSpawner()
{
	PrimaryActorTick.bCanEverTick = false;	
	
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;
	
	TriggerSphere = CreateDefaultSubobject<USphereComponent>("TriggerSphere");
	TriggerSphere->SetupAttachment(RootSceneComponent);
	
	GuideWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("GuideWidgetComponent"));
	GuideWidgetComponent->SetupAttachment(RootSceneComponent);
}

void AMetropiaCookingCustomerSpawner::BeginPlay()
{
	// BP BeginPlay에서 영업을 시작하기 전에 번호를 준비한다.
	for (int32 TableIndex = 0; TableIndex < TableActors.Num(); ++TableIndex)
	{
		if (IsValid(TableActors[TableIndex]))
		{
			TableActors[TableIndex]->SetCustomerNumber(TableIndex + 1);
		}
	}

	// 블루프린트 시작 이벤트에서 영업을 시작해도 그 상태를 유지한다.
	SetRoundBlockingEnabled(bRoundActive);
	
	UMetropiaGameProgressSubsystem* ProgressSubsystem = GetGameInstance()->GetSubsystem<UMetropiaGameProgressSubsystem>();

	if (IsValid(ProgressSubsystem))
	{
		int32 visitCount = ProgressSubsystem->GetCookingLevelVisitCount();
		if (visitCount == 1 && !bSkipFirstVisitRestriction) // 최초 시작 시 조작 비활성화 (디버그 플래그로 우회 가능)
		{
			SetActiveGuideWidget(false);
			bIsActiveInteract = false;
		}
	}
	
	Super::BeginPlay();
}

void AMetropiaCookingCustomerSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetRoundBlockingEnabled(false);
	Super::EndPlay(EndPlayReason);
}

void AMetropiaCookingCustomerSpawner::SetRoundBlockingEnabled(bool bEnabled)
{
	if (IsValid(RoundBlockingVolume))
	{
		// 볼륨의 기존 충돌 프로필은 유지하고 액터 충돌만 켜고 끈다.
		RoundBlockingVolume->SetActorEnableCollision(bEnabled);
	}
}

void AMetropiaCookingCustomerSpawner::NotifyLaneMove(bool bBegin)
{
	AMeropiaCookingPlayerController* PlayerController =
		Cast<AMeropiaCookingPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (!IsValid(PlayerController) || MoveStopPoints.IsEmpty())
	{
		return;
	}

	if (!bBegin)
	{
		PlayerController->EndLaneMove();
		return;
	}

	TArray<ATargetPoint*> Stops;
	for (ATargetPoint* Stop : MoveStopPoints)
	{
		if (IsValid(Stop))
		{
			Stops.Add(Stop);
		}
	}
	PlayerController->BeginLaneMove(Stops);
}

bool AMetropiaCookingCustomerSpawner::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
	{
		return false;
	}
	
	if (bRoundActive || bSpawningActive || (IsValid(ResultWidget) && ResultWidget->IsInViewport()))
	{
		return false;
	}
	
	if (!bIsActiveInteract)
	{
		return false;
	}
	
	StartSpawning();
	SetActiveGuideWidget(false); // 상호작용 위젯 비활성화
	UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractSoundID, GetActorLocation());
	
	return true;
}

void AMetropiaCookingCustomerSpawner::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	if (!IsValid(Interactor))
	{
		return;
	}
	
	if(!bIsActiveInteract)
	{
		return;
	}
	
	if (!bSpawningActive)
	{
		// 스폰이 안되는 상태에서만 상호작용을 보여준다.
		SetActiveGuideWidget(bFocused);
	}
}

void AMetropiaCookingCustomerSpawner::StartSpawning()
{
	UWorld* World = GetWorld();
	if (!World || bRoundActive || bSpawningActive || (IsValid(ResultWidget) && ResultWidget->IsInViewport()))
	{
		return;
	}
	
	bRoundActive = true;
	bSpawningActive = true;
	SetRoundBlockingEnabled(true);
	NotifyLaneMove(true);

	// 테이블과 라운드 기록 초기화
	ClearTable();
	ClearScores();
	LastWaitLineIndex = 0;
	
	const float Duration = FMath::Max(0.0f, SpawnDuration);
	if (Duration > 0.0f)
	{
		World->GetTimerManager().SetTimer(SpawnEndTimer,
			this, &ThisClass::HandleOnSpawnEnd, Duration, false);
	}
	OnCustomerSpawnStartSignature.Broadcast(Duration);
	UMetropiaSoundFunctionLibrary::PlayBGM(this, MetropiaCookingSoundIds::BGM_After);

	// 0초 타이머는 등록되지 않으므로 즉시 종료한다.
	if (Duration <= 0.0f)
	{
		HandleOnSpawnEnd();
		return;
	}
	
	if (bSpawnFirstCustomerImmediately)
	{
		SpawnNextCustomer();
	}
	else
	{
		ScheduleNextSpawn();
	}
}

void AMetropiaCookingCustomerSpawner::StopSpawning()
{
	bSpawningActive = false;

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(SpawnDelayTimerHandle);
	}
}

AMetropiaCookingCustomerCharacter* AMetropiaCookingCustomerSpawner::GetCustomerBySplineIndex(int32 index)
{
	AMetropiaCookingCustomerCharacter* resultCharacter = nullptr;
	
	for (AMetropiaCookingCustomerCharacter* Customer : SpawnedCustomers)
	{
		if (!Customer)
		{
			continue;
		}
		
		if (Customer->GetTargetWaitSplineIndex() == index)
		{
			resultCharacter = Customer;
			break;
		}
	}
	
	return resultCharacter;
}

void AMetropiaCookingCustomerSpawner::DespawnAll()
{
	TArray<AMetropiaCookingCustomerCharacter*> EnemiesToDestory = SpawnedCustomers;
	SpawnedCustomers.Empty();
	
	for (AMetropiaCookingCustomerCharacter* enemy : EnemiesToDestory)
	{
		if (enemy)
		{
			enemy->Destroy();
		}
	}
}

void AMetropiaCookingCustomerSpawner::SpawnNextCustomer()
{
	UWorld* World = GetWorld();
	if (!bSpawningActive || !World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(SpawnDelayTimerHandle);

	if (!IsSpawnPossible())
	{
		UE_LOG(LogTemp, Display,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer reached customer capacity."));
		StopSpawning();
		return;
	}
	
	const TSubclassOf<AMetropiaCookingCustomerCharacter> SelectedCustomerClass = PickRandomCustomerClass();
	if (!SelectedCustomerClass)
	{
		UE_LOG(LogTemp, Error,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer CustomerClass is not set."));
		StopSpawning();
		return;
	}

	if (!IsValid(SpawnSceneComponent))
	{
		UE_LOG(LogTemp, Error,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer SpawnSceneComponent is not set."));
		StopSpawning();
		return;
	}
	
	ATargetPoint* EndPoint = GetRandomEndPoint(); // 랜덤 이탈 위치 지정하기.
	if (!IsValid(EndPoint))
	{
		UE_LOG(LogTemp, Error,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer has no valid EndPoints or DespawnSceneComponent."));
		StopSpawning();
		return;
	}

	FMetropiaCookingOrderDef SelectedOrder;
	if (!TryGetRandomOrder(SelectedOrder))
	{
		UE_LOG(LogTemp, Error,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer has no order that current stock can make, and no stock-free fallback order."));
		StopSpawning();
		return;
	}
	
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const FTransform SpawnTransform = SpawnSceneComponent->GetActorTransform();
	AMetropiaCookingCustomerCharacter* SpawnedActor = 
		World->SpawnActor<AMetropiaCookingCustomerCharacter>(SelectedCustomerClass, SpawnTransform,SpawnParameters);
	if (!SpawnedActor)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer failed to spawn CustomerClass."));
		ScheduleNextSpawn();
		return;
	}
	SpawnedCustomers.Add(SpawnedActor);	
	SpawnedActor->SetReturnPosition(EndPoint->GetActorLocation());		// 돌아갈 지점 설정
	SpawnedActor->SetOrder(SelectedOrder);													    // 주문 설정	
	SpawnedActor->OnCustomerDespawnDelegate.AddDynamic(this, &ThisClass::OnCustomerDestroyed);  // 디스폰 이벤트 설정
	if (UCookingOrderWidgetController* OrderController = UMetropiaWidgetFunctionLibrary::GetCookingOrderWidgetController(this))
		OrderController->RegisterCustomer(SpawnedActor); // 스폰시 위젯컨트롤러에 참조전달
	
	
	AMeropiaCookingCustomerTableActor* EmptyTable = FindEmptyTable();
	AAIController* aiController = Cast<AAIController>(SpawnedActor->GetController());
	if (!aiController)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer failed to spawn CustomerClass."));
		StopSpawning();
		return;
	}
	
	if (!EmptyTable)
	{
		// 대기 줄에 추가
		FVector TargetMoveLocation = WaitSplineActor->GetSplinePointLocationByIndex(LastWaitLineIndex);
		// 이동
		if (aiController)
		{
			aiController->MoveToLocation(TargetMoveLocation);
			SpawnedActor->SetTargetWaitSplineIndex(LastWaitLineIndex);
			LastWaitLineIndex++;
		}	
	}
	else
	{
		aiController->MoveToLocation(EmptyTable->GetCustomerWaitTransform().GetLocation());
		SpawnedActor->SetAssignedTable(EmptyTable); // 테이블 설정
		EmptyTable->SetCustomer(SpawnedActor);		// 손님은 하나만 받는다.		
	}	
	
	RoundSpawnCount++;
	ScheduleNextSpawn();

	UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_CustomerArrive, FVector::ZeroVector);
}

TSubclassOf<AMetropiaCookingCustomerCharacter> AMetropiaCookingCustomerSpawner::PickRandomCustomerClass() const
{
	if (!SecondCustomerClass)
	{
		return CustomerClass;
	}
	if (!CustomerClass)
	{
		return SecondCustomerClass;
	}

	// FRand는 [0, 1)이므로 확률 0이면 절대 두 번째 클래스가 뽑히지 않고, 1이면 항상 뽑힌다.
	return FMath::FRand() < FMath::Clamp(SecondCustomerSpawnChance, 0.0f, 1.0f) ? SecondCustomerClass : CustomerClass;
}

ATargetPoint* AMetropiaCookingCustomerSpawner::GetRandomEndPoint() const
{
	TArray<ATargetPoint*> ValidEndPoints;
	for (const TObjectPtr<ATargetPoint>& EndPoint : EndPoints)
	{
		if (IsValid(EndPoint.Get()))
		{
			ValidEndPoints.Add(EndPoint.Get());
		}
	}

	if (!ValidEndPoints.IsEmpty())
	{
		return ValidEndPoints[FMath::RandHelper(ValidEndPoints.Num())];
	}

	// 기존 레벨의 단일 퇴장 지점 설정도 계속 사용할 수 있도록 한다.
	return IsValid(DespawnSceneComponent) ? DespawnSceneComponent.Get() : nullptr;
}

void AMetropiaCookingCustomerSpawner::ScheduleNextSpawn()
{
	UWorld* World = GetWorld();
	if (!bSpawningActive || !World)
	{
		return;
	}

	if (World->GetTimerManager().IsTimerActive(SpawnDelayTimerHandle))
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		SpawnDelayTimerHandle,
		this,
		&ThisClass::SpawnNextCustomer,
		GetRandomSpawnDelay(),
		false);
}

float AMetropiaCookingCustomerSpawner::GetRandomSpawnDelay() const
{
	// 최솟값과 최댓값이 뒤집혀 설정되어도 동작하도록 정렬한다.
	const float MinDelay = FMath::Min(SpawnDelayMin, SpawnDelayMax);
	const float MaxDelay = FMath::Max(SpawnDelayMin, SpawnDelayMax);
	return FMath::Max(FMath::FRandRange(MinDelay, MaxDelay), KINDA_SMALL_NUMBER);
}

AMeropiaCookingCustomerTableActor* AMetropiaCookingCustomerSpawner::FindEmptyTable() const
{
	for (const TObjectPtr<AMeropiaCookingCustomerTableActor>& TableActor : TableActors)
	{
		if (IsValid(TableActor.Get()) && TableActor->IsEmpty()) // 테이블이 꽉차있나 확인
		{
			return TableActor.Get();
		}
	}
	
	return nullptr;
}

void AMetropiaCookingCustomerSpawner::ShowResultWidget()
{
	APlayerController* PlayerController =
	UGameplayStatics::GetPlayerController(this, 0);

	if (!IsValid(PlayerController)
		|| !PlayerController->IsLocalController()
		|| !ResultWidgetClass)
	{
		return;
	}

	// 위젯 설정
	if (!IsValid(ResultWidget))
	{
		ResultWidget = CreateWidget<UMetropiaCookingResultWidget>(
				PlayerController,
				ResultWidgetClass);

		if (!IsValid(ResultWidget))
		{
			return;
		}
	}

	// 값 설정
	int32 SuccessCount = 0;
	int32 EarnedMoney = 0;

	if (UWorld* World = GetWorld())
	{
		if (AMeropiaCookingGameMode* GameMode =
			Cast<AMeropiaCookingGameMode>(World->GetAuthGameMode()))
		{
			SuccessCount =
				FMath::Max(0, GameMode->GetScore() - RoundStartScore);

			// 소지금 증감과 별개로 이번 영업의 실제 판매 금액만 합산한다.
			for (const FMetropiaCookingItemSales& Sales : GameMode->GetItemSales())
			{
				EarnedMoney += Sales.EarnedMoney;
			}
			ResultWidget->SetItemSales(GameMode->GetItemSales());
		}
	}

	// 영업 종료 시 아직 주문을 완료하지 못한 손님도 실패로 처리
	const int32 FailCount = RoundSpawnCount - SuccessCount;

	ResultWidget->SetSuccessCount(SuccessCount);
	ResultWidget->SetFailCount(FailCount);
	ResultWidget->SetTotalEarnMoney(EarnedMoney);

	if (!ResultWidget->IsInViewport())
	{
		ResultWidget->AddToViewport(100);
	}

	ResultWidget->Show();

	// 인풋 설정
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(ResultWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(
		EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);

	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
}

void AMetropiaCookingCustomerSpawner::HandleOnSpawnEnd()
{
	if (!bRoundActive)
	{
		return;
	}

	// 결과창과 영업 종료 이벤트가 소지금을 조회하기 전에 미흡수 판매 보상을 정산한다.
	if (AMeropiaCookingGameMode* GameMode = GetWorld()->GetAuthGameMode<AMeropiaCookingGameMode>())
	{
		GameMode->CoinRewardComponent->FlushPendingRewards();
	}

	// 마지막 손님의 퇴장을 기다리지 않고 종료 시점에 바로 정산한다.
	StopSpawning();
	GetWorldTimerManager().ClearTimer(SpawnEndTimer);
	SetRoundBlockingEnabled(false);
	ShowResultWidget();

	// 남은 손님을 제거할 때 스폰이 다시 예약되지 않도록 먼저 라운드를 종료한다.
	bRoundActive = false;
	NotifyLaneMove(false);
	DespawnAll();
	ClearTable();
	LastWaitLineIndex = 0;

	OnCustomerSpawnEndSignature.Broadcast();
	UMetropiaSoundFunctionLibrary::PlayBGM(this, MetropiaCookingSoundIds::BGM_Before);
}

namespace
{
	bool HasStockRequirement(const FMetropiaCookingOrderDef& Order)
	{
		for (const TPair<EMeropiaCookingIngredientType, int32>& Pair : Order.RequiredStock)
		{
			if (Pair.Value > 0)
			{
				return true;
			}
		}
		return false;
	}
}

/**
 * @brief PickRate값에 따라서 주문을 랜덤으로 정하는 함수
 * @author 이성호
 * @details 재고로 만들 수 있는 주문만 후보로 삼는다. 후보가 하나도 없으면 필요 재고가 없는 주문(충무김밥)을
 *			PickRate와 무관하게 동일 확률로 골라 폴백한다. 폴백할 주문도 없으면 false를 반환한다.
 */
bool AMetropiaCookingCustomerSpawner::TryGetRandomOrder(FMetropiaCookingOrderDef& OutOrder) const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UMeropiaCookingIngredientStockSubsystem* StockSubsystem = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>() : nullptr;
	const TMap<EMeropiaCookingIngredientType, int32> OutstandingDemand = CollectOutstandingStockDemand();

	float TotalWeight = 0.f;
	for (const FMetropiaCookingOrderDef& Order : CookingOrders)
	{
		if (Order.ItemActor && Order.PickRate > 0.f && CanFulfillOrder(Order, OutstandingDemand, StockSubsystem))
		{
			TotalWeight += Order.PickRate;
		}
	}

	if (TotalWeight > 0.f)
	{
		float RandomWeight = FMath::FRand() * TotalWeight;
		const FMetropiaCookingOrderDef* LastValidOrder = nullptr;

		for (const FMetropiaCookingOrderDef& Order : CookingOrders)
		{
			if (!Order.ItemActor || Order.PickRate <= 0.f
				|| !CanFulfillOrder(Order, OutstandingDemand, StockSubsystem))
			{
				continue;
			}

			LastValidOrder = &Order;
			if (RandomWeight < Order.PickRate)
			{
				OutOrder = Order;
				return true;
			}

			RandomWeight -= Order.PickRate;
		}

		OutOrder = *LastValidOrder;
		return true;
	}

	// 재고로 만들 수 있는 주문이 없다. 게임 중 재고가 늘지 않으므로 무재고 주문으로 폴백한다.
	TArray<const FMetropiaCookingOrderDef*> FallbackOrders;
	for (const FMetropiaCookingOrderDef& Order : CookingOrders)
	{
		if (Order.ItemActor && !HasStockRequirement(Order))
		{
			FallbackOrders.Add(&Order);
		}
	}

	if (FallbackOrders.IsEmpty())
	{
		return false;
	}

	OutOrder = *FallbackOrders[FMath::RandHelper(FallbackOrders.Num())];
	return true;
}

TMap<EMeropiaCookingIngredientType, int32> AMetropiaCookingCustomerSpawner::CollectOutstandingStockDemand() const
{
	TMap<EMeropiaCookingIngredientType, int32> Demand;
	for (const AMetropiaCookingCustomerCharacter* Customer : SpawnedCustomers)
	{
		if (!IsValid(Customer))
		{
			continue;
		}

		// 서빙을 마쳤거나 떠나는 손님의 주문은 더 이상 재료를 요구하지 않는다.
		const EMetropiaCookingCustomerState State = Customer->GetState();
		if (State == EMetropiaCookingCustomerState::Served || State == EMetropiaCookingCustomerState::Leaving)
		{
			continue;
		}

		for (const TPair<EMeropiaCookingIngredientType, int32>& Pair : Customer->GetOrder().RequiredStock)
		{
			if (Pair.Value > 0)
			{
				int32& Total = Demand.FindOrAdd(Pair.Key);
				Total = static_cast<int32>(FMath::Min(static_cast<int64>(Total) + Pair.Value,
					static_cast<int64>(MAX_int32)));
			}
		}
	}
	return Demand;
}

bool AMetropiaCookingCustomerSpawner::CanFulfillOrder(const FMetropiaCookingOrderDef& Order,
	const TMap<EMeropiaCookingIngredientType, int32>& OutstandingDemand,
	const UMeropiaCookingIngredientStockSubsystem* StockSubsystem)
{
	if (!HasStockRequirement(Order))
	{
		return true;
	}

	if (!IsValid(StockSubsystem))
	{
		return false;
	}

	// 이 주문이 쓰는 재료 타입만 비교한다. 다른 재료의 수요가 이 주문의 가능 여부를 막지 않게 한다.
	TMap<EMeropiaCookingIngredientType, int32> Needed;
	for (const TPair<EMeropiaCookingIngredientType, int32>& Pair : Order.RequiredStock)
	{
		if (Pair.Value > 0)
		{
			const int64 Total = static_cast<int64>(OutstandingDemand.FindRef(Pair.Key)) + Pair.Value;
			Needed.Add(Pair.Key, static_cast<int32>(FMath::Min(Total, static_cast<int64>(MAX_int32))));
		}
	}
	return StockSubsystem->HasStockForAll(Needed);
}

void AMetropiaCookingCustomerSpawner::ClearTable()
{
	for (const TObjectPtr<AMeropiaCookingCustomerTableActor>& TableActor : TableActors)
	{
		if (IsValid(TableActor.Get())) // 테이블이 꽉차있나 확인
		{
			TableActor->ClearCustomer();	// 점유하는 현재 손님 제거
			TableActor->ClearWaitIndex();   // 다음 인덱스 값 초기화
		}
	}
}

void AMetropiaCookingCustomerSpawner::ClearScores()
{
	RoundSpawnCount = 0;
	RoundStartScore = 0;
	RoundStartMoney = 0;
	if (AMeropiaCookingGameMode* GameMode = Cast<AMeropiaCookingGameMode>(GetWorld()->GetAuthGameMode()))
	{
		RoundStartScore = GameMode->GetScore();
		RoundStartMoney = GameMode->GetMoney();
		GameMode->ResetItemSales(CookingOrders);
	}
}

/**
 * @brief 파괴된 손님의 빈자리를 채우도록 다음 스폰을 예약하는 함수
 * @author 이성호
 * @details 이미 스폰 타이머가 실행 중이면 기존 예약을 유지한다.
 */
void AMetropiaCookingCustomerSpawner::OnCustomerDestroyed(AMetropiaCookingCustomerCharacter* character)
{
	// 1. 대기줄이면 앞으로 땡긴다.
	// 2. 테이블에 있던 캐릭터가 파괴되면 가장 앞에 있는 캐릭터를 찾아서 빈 테이블에 이동시킨다.
	
	if (!character)
	{
		return;
	}
	const int RemoveCustomerIndex = character->GetTargetWaitSplineIndex();
	SpawnedCustomers.Remove(character);
	if (!bRoundActive)
	{
		return;
	}
	
	// 테이블 채우기
	if (RemoveCustomerIndex < 0) 
	{
		if (FillTable())
		{
			MoveUp(0); // 테이블을 채웠으면 앞으로 이동			
		}
	}
	else // 줄을 앞으로 땡긴다.
	{
		MoveUp(RemoveCustomerIndex);			
	}
	
	if (IsSpawnPossible()) // 라운드 진행 중 빈자리가 생기면 랜덤 딜레이 후 스폰을 재개한다.
	{
		bSpawningActive = true;
		ScheduleNextSpawn();
	}
}

/**
 * @brief 테이블에 손님을 채운다.
 * @return 테이블에 손님을 못채우면 false 그렇지 않으면 true
 */
bool AMetropiaCookingCustomerSpawner::FillTable()
{
	// 맨 앞에 있는 대상을 찾아서 테이블로 보낸다.
	for (AMetropiaCookingCustomerCharacter* customer : SpawnedCustomers)
	{
		if (!customer) continue;
		
		AMetropiaCustomerAIController* AIController = Cast<AMetropiaCustomerAIController>(customer->GetController());
		if (!AIController) continue;
		
		AMeropiaCookingCustomerTableActor* table = customer->GetAssignedTable();
		if (table) continue; // 테이블에 있는 대상은 무시
		
		table = FindEmptyTable();
		
		if(!table) return false; // 테이블이 다 찼으면 종료
		
		// 앞으로 이동
		int waitSplineIndex = customer->GetTargetWaitSplineIndex();
		if (waitSplineIndex == 0)
		{
			table->SetCustomer(customer);
			customer->SetAssignedTable(table);
			FTransform targetTransform = table->GetCustomerWaitTransform();
			AIController->MoveToLocation(targetTransform.GetLocation());	
			customer->SetState(EMetropiaCookingCustomerState::MovingToTable);	
			break;
		}
	}
	
	return true;
}

void AMetropiaCookingCustomerSpawner::MoveUp(int emptyIndex)
{
	// emptyIndex를 기준으로  앞으로 한 칸 씩 앞으로 온다.
	for (AMetropiaCookingCustomerCharacter* customer : SpawnedCustomers)
	{
		if (!customer) continue;
		
		AMetropiaCustomerAIController* AIController = Cast<AMetropiaCustomerAIController>(customer->GetController());
		if (!AIController) continue;
		
		AMeropiaCookingCustomerTableActor* table = customer->GetAssignedTable();
		if (table) continue; // 테이블에 있는 대상은 무시
		
		// 앞으로 이동
		int waitSplineIndex = customer->GetTargetWaitSplineIndex();
		if (waitSplineIndex < emptyIndex) continue; // 앞에 있는 손님은 이동하지 않는다.
		
		FVector targetLocation = WaitSplineActor->GetSplinePointLocationByIndex(waitSplineIndex - 1);
		customer->SetTargetWaitSplineIndex(waitSplineIndex - 1);	
		AIController->MoveToLocation(targetLocation);		
		customer->SetState(EMetropiaCookingCustomerState::MovingToTable);		
	}
	
	LastWaitLineIndex--;
}

bool AMetropiaCookingCustomerSpawner::IsSpawnPossible() const
{
	const int32 WaitLineCapacity = IsValid(WaitSplineActor) ? WaitSplineActor->GetSplinePointsCount() : 0;
	const int32 CustomerCapacity = TableActors.Num() + WaitLineCapacity;
	return SpawnedCustomers.Num() < CustomerCapacity;
}

void AMetropiaCookingCustomerSpawner::SetActiveGuideWidget(bool bActive)
{
	if (GuideWidgetComponent)
	{
		GuideWidgetComponent->SetVisibility(bActive);		
	}
}
