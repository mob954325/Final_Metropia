#include "MetropiaCookingCustomerSpawner.h"

#include "MeropiaCookingCustomerTableActor.h"
#include "Components/SphereComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/TargetPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/AI/MetropiaCustomerAIController.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Business/Recipe/MetropiaRecipeCreateWidget.h"
#include "Metropia/UI/Cooking/MetropiaCookingResultWidget.h"

AMetropiaCookingCustomerSpawner::AMetropiaCookingCustomerSpawner()
{
	PrimaryActorTick.bCanEverTick = false;	
	
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;
	
	TriggerSphere = CreateDefaultSubobject<USphereComponent>("TriggerSphere");
	TriggerSphere->SetupAttachment(RootSceneComponent);
}

void AMetropiaCookingCustomerSpawner::BeginPlay()
{
	Super::BeginPlay();
}

bool AMetropiaCookingCustomerSpawner::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
	{
		return false;
	}
	
	if (bSpawningActive) // 이미 스폰 활성화가 되어있음.
	{
		return false;
	}
	
	StartSpawning();
	GetWorldTimerManager().SetTimer(SpawnEndTimer, 
		this, &AMetropiaCookingCustomerSpawner::HandleOnSpawnEnd, SpawnDuration, false);
	
	return true;
}

void AMetropiaCookingCustomerSpawner::StartSpawning()
{
	if (bSpawningActive)
	{
		return;
	}
	
	bSpawningActive = true;
	SpawnNextCustomer();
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
	
	if (index >= MaxSpawnCount)
	{
		UE_LOG(LogTemp, Error, TEXT("GetCustomerBySplineindex : index is of range"));
		return nullptr;
	}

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
	
	AMeropiaCookingCustomerTableActor* EmptyTable = FindEmptyTable();
	if (!EmptyTable)
	{
		return;
	}
	
	if (!CustomerClass)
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

	FMetropiaCookingOrderDef SelectedOrder;
	if (!TryGetRandomOrder(SelectedOrder))
	{
		UE_LOG(LogTemp, Error,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer has no valid weighted order."));
		StopSpawning();
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const FTransform SpawnTransform = SpawnSceneComponent->GetActorTransform();
	AMetropiaCookingCustomerCharacter* SpawnedActor = 
		World->SpawnActor<AMetropiaCookingCustomerCharacter>(CustomerClass, SpawnTransform,SpawnParameters);
	if (!SpawnedActor)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer failed to spawn CustomerClass."));
		ScheduleNextSpawn();
		return;
	}
	
	SpawnedCustomers.Add(SpawnedActor);
	
	RoundSpawnCount++;
	SpawnedActor->SetReturnPosition(SpawnTransform.GetLocation());
	SpawnedActor->SetOrder(SelectedOrder);
	SpawnedActor->OnCustomerDespawnDelegate.AddDynamic(this, &ThisClass::OnCustomerDestroyed);
	SpawnedActor->SetAssignedTable(EmptyTable);
	int pointIndex = EmptyTable->GetNextWaitSplinePointIndex();
	if (pointIndex == 0)
	{
		EmptyTable->SetCustomer(SpawnedActor);		
	}

	EmptyTable->IncreaseNextIndex();
	ScheduleNextSpawn();

	UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_CustomerArrive, FVector::ZeroVector);
}

void AMetropiaCookingCustomerSpawner::ScheduleNextSpawn()
{
	UWorld* World = GetWorld();
	if (!bSpawningActive || !World || !FindEmptyTable())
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
		1.f,
		false);
}

AMeropiaCookingCustomerTableActor* AMetropiaCookingCustomerSpawner::FindEmptyTable() const
{
	for (const TObjectPtr<AMeropiaCookingCustomerTableActor>& TableActor : TableActors)
	{
		if (IsValid(TableActor.Get()) && !TableActor->IsWaitLineIsFull()) // 테이블이 꽉차있나 확인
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

			EarnedMoney =
				FMath::Max(0, GameMode->GetMoney() - RoundStartMoney);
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
	// 스폰 중단 및 손님 제거
	StopSpawning();
	ShowResultWidget();
	DespawnAll();
	
	// 테이블 초기화
	ClearTable();
	ClearScores();
}

/**
 * @brief PickRate값에 따라서 주문을 랜덤으로 정하는 함수
 * @author 이성호
 */
bool AMetropiaCookingCustomerSpawner::TryGetRandomOrder(FMetropiaCookingOrderDef& OutOrder) const
{
	float TotalWeight = 0.f;
	for (const FMetropiaCookingOrderDef& Order : CookingOrders)
	{
		if (Order.ItemActor && Order.PickRate > 0.f)
		{
			TotalWeight += Order.PickRate;
		}
	}
	
	if (TotalWeight <= 0.f)
	{
		return false;
	}

	float RandomWeight = FMath::FRand() * TotalWeight;
	const FMetropiaCookingOrderDef* LastValidOrder = nullptr;

	for (const FMetropiaCookingOrderDef& Order : CookingOrders)
	{
		if (!Order.ItemActor || Order.PickRate <= 0.f)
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
}

/**
 * @brief 파괴된 손님의 빈자리를 채우도록 다음 스폰을 예약하는 함수
 * @author 이성호
 * @details 이미 스폰 타이머가 실행 중이면 기존 예약을 유지한다.
 */
void AMetropiaCookingCustomerSpawner::OnCustomerDestroyed(AMetropiaCookingCustomerCharacter* character)
{
	ScheduleNextSpawn();
	
	if (!character)
	{
		return;
	}
	const int RemoveCustomerIndex = character->GetTargetWaitSplineIndex();
	const AMeropiaCookingCustomerTableActor* RemovedCustomerTable = character->GetAssignedTable();
	SpawnedCustomers.Remove(character);
	if (RemoveCustomerIndex < 0 || !IsValid(RemovedCustomerTable))
	{
		return;
	}
	
	// 같은 테이블에서 제거된 손님 뒤에 대기 중인 손님만 한 칸씩 당긴다.
	for (AMetropiaCookingCustomerCharacter* customer : SpawnedCustomers)
	{
		if (!customer) continue;
		
		AMetropiaCustomerAIController* AIController = Cast<AMetropiaCustomerAIController>(customer->GetController());
		if (!AIController) continue;
		
		AMeropiaCookingCustomerTableActor* table = customer->GetAssignedTable();
		if (!table || table != RemovedCustomerTable) continue;
		
		// 앞으로 이동
		int waitSplineIndex = customer->GetTargetWaitSplineIndex();
		if (waitSplineIndex <= RemoveCustomerIndex) continue; // 앞에 있는 손님은 이동하지 않는다.
		
		if (waitSplineIndex < 0) continue;		
		if (customer->GetState() != EMetropiaCookingCustomerState::Waiting) continue; // 바로 스폰 되는 캐릭터 이동 방지
		
		int targetSplineIndex = waitSplineIndex - 1;
		
		customer->SetState(EMetropiaCookingCustomerState::MovingToTable);
		
		FVector targetLocation = table->GetWorldWaitSplinePointLocation(targetSplineIndex);
		customer->SetTargetWaitSplineIndex(targetSplineIndex);
		
		AIController->MoveToLocation(targetLocation);	
		
		// 테이블 대상 준비
		if (targetSplineIndex == 0)
		{
			table->SetCustomer(customer);
		}
	}
}
