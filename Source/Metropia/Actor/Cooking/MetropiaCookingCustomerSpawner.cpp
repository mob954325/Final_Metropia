/*
* [260922] 손님 스폰 시작 시 지속 시간을 전달하는 델리게이트 호출 추가
* [260923] 새 손님을 주문 프레젠터에 등록
* [260923] 주문 위젯 컨트롤러 조회를 공용 함수로 정리
* @date 2026-09-22
* @date 2026-09-23
*/

#include "MetropiaCookingCustomerSpawner.h"

#include "MeropiaCookingCustomerTableActor.h"
#include "Components/SphereComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/TargetPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/AI/MetropiaCustomerAIController.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Components/UI/Cooking/Order/CookingOrderWidgetController.h"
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
	OnCustomerSpawnStartSignature.Broadcast(SpawnDuration);
	
	return true;
}

void AMetropiaCookingCustomerSpawner::StartSpawning()
{
	if (bSpawningActive)
	{
		return;
	}
	
	bSpawningActive = true;
	
	// 테이블 초기화
	ClearTable();
	ClearScores();
	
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
	
	if (!IsValid(DespawnSceneComponent))
	{
		UE_LOG(LogTemp, Error,
			TEXT("AMetropiaCookingCustomerSpawner::SpawnNextCustomer DespawnSceneComponent is not set."));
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
	SpawnedActor->SetReturnPosition(DespawnSceneComponent->GetActorLocation());		// 돌아갈 지점 설정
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
		1.f,
		false);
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
	// DespawnAll();
	bIsTimerEnd = true;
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
	// 1. 대기줄이면 앞으로 땡긴다.
	// 2. 테이블에 있던 캐릭터가 파괴되면 가장 앞에 있는 캐릭터를 찾아서 빈 테이블에 이동시킨다.
	
	ScheduleNextSpawn();
	
	if (!character)
	{
		return;
	}
	const int RemoveCustomerIndex = character->GetTargetWaitSplineIndex();
	SpawnedCustomers.Remove(character);
	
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
	
	if (!bIsTimerEnd && IsSpawnPossible()) // 끝나지 않고 스폰이 가능하면 스폰하기
	{
		SpawnNextCustomer();
		bSpawningActive = true;
	}
	
	// 마지막 손님이고 시간이 종료되면 결과 창보여주기
	if (bIsTimerEnd && SpawnedCustomers.IsEmpty()) // 
	{
		ShowResultWidget();		
		bIsTimerEnd = false;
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
