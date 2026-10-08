#include "MetropiaCookingCustomerSpawner.h"

#include "MeropiaCookingCustomerTableActor.h"
#include "Engine/TargetPoint.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

AMetropiaCookingCustomerSpawner::AMetropiaCookingCustomerSpawner()
{
	PrimaryActorTick.bCanEverTick = false;	
}

void AMetropiaCookingCustomerSpawner::BeginPlay()
{
	Super::BeginPlay();
	
	StartSpawning();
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

	SpawnedActor->SetReturnPosition(SpawnTransform.GetLocation());
	SpawnedActor->SetOrder(SelectedOrder);
	SpawnedActor->OnCustomerDespawnDelegate.AddDynamic(this, &ThisClass::OnCustomerDestroyed);
	EmptyTable->SetCustomer(SpawnedActor);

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
		if (IsValid(TableActor.Get()) && TableActor->IsEmpty())
		{
			return TableActor.Get();
		}
	}
	
	return nullptr;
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

/**
 * @brief 파괴된 손님의 빈자리를 채우도록 다음 스폰을 예약하는 함수
 * @author 이성호
 * @details 이미 스폰 타이머가 실행 중이면 기존 예약을 유지한다.
 */
void AMetropiaCookingCustomerSpawner::OnCustomerDestroyed()
{
	ScheduleNextSpawn();
}
