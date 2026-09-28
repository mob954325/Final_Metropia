#include "MetropiaTrainCallButtonActor.h"

#include "Metropia/Actor/Environment/MetropiaEnemySpawnerActor.h"
#include "Metropia/Actor/Environment/MetropiaTrainArea.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"

AMetropiaTrainCallButtonActor::AMetropiaTrainCallButtonActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	
}

void AMetropiaTrainCallButtonActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (WaveSpawner)
	{
		WaveSpawner->OnAllSpawnedEnemyDead.AddDynamic(this, &AMetropiaTrainCallButtonActor::OnWaveComplete);
	}
}


bool AMetropiaTrainCallButtonActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
	{
		return false;
	}
	
	if (!IsValid(TargetTrain))
	{
		return false;
	}

	if (!InteractionSFXID.IsNone())
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractionSFXID, FVector::ZeroVector);
	}
	
	// 열차 부르기 
	if (WaveSpawner)
	{
		WaveSpawner->ActivateSpawner();
	}
	else
	{
		TargetTrain->MoveToButtonPoint();
	}
	
	return true;
}

void AMetropiaTrainCallButtonActor::OnWaveComplete()
{
	if (!IsValid(TargetTrain))
	{
		return;
	}

	if (TrainArriveDelay <= 0.f)
	{
		OnWaveCompleteTimerEnd();
		return;
	}

	// 바로 열지 않고 일정 시간 뒤에 빛이 꺼지며 열린다.	
	PlayTrainLight(true);
	
	// 문 열기 타이머
	GetWorldTimerManager().SetTimer(
		DoorSequenceTimerHandle,
		this,
		&ThisClass::DoorSequenceTimerEnd,
		DoorOpenDelay,
		false);
	
	// 열차 이동 타이머
	GetWorldTimerManager().SetTimer(
		WaveCompleteTimerHandle,
		this,
		&ThisClass::OnWaveCompleteTimerEnd,
		TrainArriveDelay,
		false);
}

void AMetropiaTrainCallButtonActor::DoorSequenceTimerEnd()
{
	PlayTrainLight(false);
	PlayTrainOpen(false);
}

void AMetropiaTrainCallButtonActor::OnWaveCompleteTimerEnd()
{
	if (IsValid(TargetTrain))
	{
		TargetTrain->MoveToButtonPoint();
	}
}
