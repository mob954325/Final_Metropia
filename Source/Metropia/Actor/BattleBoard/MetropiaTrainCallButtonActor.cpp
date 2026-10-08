/*
* [261006] 호출 성공 시 경고 알림, 웨이브 완료 시 열차 진입 안내 실행
* [261006] 하드코딩 문구를 제거하고 문구 DT RowName 정적 조회로 변경
* @date 2026-10-06
*/
#include "MetropiaTrainCallButtonActor.h"

#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"

#include "Metropia/Actor/Environment/MetropiaEnemySpawnerActor.h"
#include "Metropia/Actor/Environment/MetropiaTrainArea.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaInteractionNoticeFunctionLibrary.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "TimerManager.h"

AMetropiaTrainCallButtonActor::AMetropiaTrainCallButtonActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	
}

void AMetropiaTrainCallButtonActor::BeginPlay()
{
	Super::BeginPlay();
	BindWaveSpawner();
}

void AMetropiaTrainCallButtonActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopWaitingSequence();
	GetWorldTimerManager().ClearTimer(WaveCompleteTimerHandle);
	GetWorldTimerManager().ClearTimer(DoorSequenceTimerHandle);
	UnbindWaveSpawner();
	Super::EndPlay(EndPlayReason);
}

void AMetropiaTrainCallButtonActor::BindWaveSpawner()
{
	if (BoundWaveSpawner == WaveSpawner)
	{
		return;
	}
	UnbindWaveSpawner();
	BoundWaveSpawner = WaveSpawner;
	if (IsValid(BoundWaveSpawner))
	{
		BoundWaveSpawner->OnAllSpawnedEnemyDead.AddUniqueDynamic(this, &ThisClass::OnWaveComplete);
		BoundWaveSpawner->OnSpawnFailed.AddUniqueDynamic(this, &ThisClass::OnWaveSpawnFailed);
	}
}

void AMetropiaTrainCallButtonActor::UnbindWaveSpawner()
{
	if (IsValid(BoundWaveSpawner))
	{
		BoundWaveSpawner->OnAllSpawnedEnemyDead.RemoveDynamic(this, &ThisClass::OnWaveComplete);
		BoundWaveSpawner->OnSpawnFailed.RemoveDynamic(this, &ThisClass::OnWaveSpawnFailed);
	}
	BoundWaveSpawner = nullptr;
}

bool AMetropiaTrainCallButtonActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || !IsValid(Interactor) || !IsValid(TargetTrain) || bCallStarted)
	{
		return false;
	}

	if (IsValid(WaveSpawner))
	{
		if (WaveSpawner->GetSpawnerState() != EMetropiaSpawnerState::Inactive)
		{
			return false;
		}
		BindWaveSpawner();
		bCallStarted = true;
		bCallFailed = false;
		bWaveCompleted = false;
		BoundWaveSpawner->ActivateSpawner(Cast<AMetropiaCharacter>(Interactor));
		if (bCallFailed || BoundWaveSpawner->GetSpawnerState() == EMetropiaSpawnerState::Failed)
		{
			bCallStarted = false;
			return false;
		}
		if (!bWaveCompleted)
		{
			UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(this,
				UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, CallWarningTextRow), CallWarningEffectRow);
			StartWaitingSequence();
		}
	}
	else
	{
		bCallStarted = true;
		TargetTrain->MoveToButtonPoint();
		UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(this,
			UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, TrainReadyTextRow), TrainReadyEffectRow);
	}

	if (!InteractionSFXID.IsNone())
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractionSFXID, FVector::ZeroVector);
	}	
	return true;
}

void AMetropiaTrainCallButtonActor::OnWaveSpawnFailed(FName Reason)
{
	if (!bCallStarted || bWaveCompleted)
	{
		return;
	}
	bCallFailed = true;
	StopWaitingSequence();
}

void AMetropiaTrainCallButtonActor::OnWaveComplete()
{
	if (!bCallStarted || bCallFailed || bWaveCompleted)
	{
		return;
	}
	bWaveCompleted = true;
	StopWaitingSequence();

	if (!IsValid(TargetTrain))
	{
		return;
	}

	UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(this,
		UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, TrainReadyTextRow), TrainReadyEffectRow);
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

void AMetropiaTrainCallButtonActor::StartWaitingSequence()
{
	if (IsValid(ActiveWaitingSequencePlayer) || !IsValid(WaitingSequenceActor))
	{
		return;
	}

	ULevelSequencePlayer* Player = WaitingSequenceActor->GetSequencePlayer();
	// 다른 호출자가 이미 재생 중인 시퀀스는 가져오거나 정지하지 않는다.
	if (!IsValid(Player) || !IsValid(Player->GetSequence()) || Player->IsPlaying() || Player->IsPaused())
	{
		return;
	}

	ActiveWaitingSequencePlayer = Player;
	Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Player->GetStartTime().Time, EUpdatePositionMethod::Jump));
	Player->PlayLooping(bLoopWaitingSequence ? -1 : 0);
}

void AMetropiaTrainCallButtonActor::StopWaitingSequence()
{
	ULevelSequencePlayer* Player = ActiveWaitingSequencePlayer;
	ActiveWaitingSequencePlayer = nullptr;
	if (IsValid(Player))
	{
		// 정지 시 상태 복원 여부는 시퀀스의 완료 설정을 따른다.
		Player->Stop();
	}
}
