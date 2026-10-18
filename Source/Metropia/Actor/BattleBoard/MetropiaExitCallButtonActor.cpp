/*
* [261014] 디자이너 배치 전환에 따라 빈 C++ 위젯 생성 경로 제거
* @date 2026-10-14
* [261013] 실제 탈출 대기시간으로 위젯 시작, 조기 완료 도착 표시와 실패·종료 정리 추가
* @date 2026-10-13
* [261006] 호출 성공 시 경고 알림, 탈출 준비 완료 시 도착 안내 실행
* [261006] 하드코딩 문구를 제거하고 문구 DT RowName 정적 조회로 변경
* @date 2026-10-06
*/
#include "MetropiaExitCallButtonActor.h"

#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"

#include "Metropia/Actor/Environment/MetropiaEnemySpawnerActor.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/GameInstance/MetropiaInteractionNoticeFunctionLibrary.h"
#include "TimerManager.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Battle/Escape/MetropiaEscapeTimerWidget.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AMetropiaExitCallButtonActor::AMetropiaExitCallButtonActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AMetropiaExitCallButtonActor::BeginPlay()
{
	Super::BeginPlay();
	BindWaveSpawner();
}

void AMetropiaExitCallButtonActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopWaitingSequence();
	RemoveEscapeTimer();
	GetWorldTimerManager().ClearTimer(ExitOpenTimerHandle);
	UnbindWaveSpawner();
	Super::EndPlay(EndPlayReason);
}

void AMetropiaExitCallButtonActor::BindWaveSpawner()
{
	if (BoundWaveSpawner == WaveSpawner)
	{
		return;
	}

	UnbindWaveSpawner();
	BoundWaveSpawner = WaveSpawner;
	if (IsValid(BoundWaveSpawner))
	{
		BoundWaveSpawner->OnEncounterCleared.AddUniqueDynamic(this, &ThisClass::OnWaveComplete);
		BoundWaveSpawner->OnSpawnFailed.AddUniqueDynamic(this, &ThisClass::OnWaveSpawnFailed);
	}
}

void AMetropiaExitCallButtonActor::UnbindWaveSpawner()
{
	if (IsValid(BoundWaveSpawner))
	{
		BoundWaveSpawner->OnEncounterCleared.RemoveDynamic(this, &ThisClass::OnWaveComplete);
		BoundWaveSpawner->OnSpawnFailed.RemoveDynamic(this, &ThisClass::OnWaveSpawnFailed);
	}
	BoundWaveSpawner = nullptr;
}

bool AMetropiaExitCallButtonActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || !IsValid(Interactor) || !IsValid(WaveSpawner) || bCallStarted || bExitReady ||
		WaveSpawner->GetSpawnerState() != EMetropiaSpawnerState::Inactive)
	{
		return false;
	}

	if (CompletionCondition != EMetropiaExitCompletionCondition::AllEnemiesDead &&
		(!FMath::IsFinite(ExitOpenDelay) || ExitOpenDelay < 0.f))
	{
		return false;
	}

	BindWaveSpawner();
	ActiveCompletionCondition = CompletionCondition;
	bCallFailed = false;
	// 활성화 중 실패 이벤트가 즉시 발생할 수 있으므로 먼저 호출 상태를 기록한다.
	bCallStarted = true;
	BoundWaveSpawner->ActivateSpawner(Cast<AMetropiaCharacter>(Interactor));
	if (bCallFailed || BoundWaveSpawner->GetSpawnerState() == EMetropiaSpawnerState::Failed)
	{
		bCallStarted = false;
		return false;
	}

	// 즉시 완료되는 호출에는 대기 연출을 시작하지 않는다.
	if (!bExitReady && (ActiveCompletionCondition == EMetropiaExitCompletionCondition::AllEnemiesDead || ExitOpenDelay > 0.f))
	{
		UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(this,
			UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, CallWarningTextRow), CallWarningEffectRow);
		StartWaitingSequence();
	}

	if (ActiveCompletionCondition != EMetropiaExitCompletionCondition::AllEnemiesDead)
	{
		if (ExitOpenDelay <= 0.f)
		{
			OnExitOpenTimerExpired();
		}
		else if (!bExitReady)
		{
			ExitCallEndTime = GetWorld()->GetTimeSeconds() + ExitOpenDelay;
			GetWorldTimerManager().SetTimer(ExitOpenTimerHandle, this, &ThisClass::OnExitOpenTimerExpired, ExitOpenDelay, false);
		}
	}
	
	ShowEscapeTimer(Interactor);
	UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractionSFXID, GetActorLocation());
	
	return true;
}

void AMetropiaExitCallButtonActor::OnWaveComplete()
{
	if (ActiveCompletionCondition != EMetropiaExitCompletionCondition::TimeElapsed)
	{
		CompleteExitCall();
	}
}

void AMetropiaExitCallButtonActor::OnExitOpenTimerExpired()
{
	CompleteExitCall();
}

void AMetropiaExitCallButtonActor::CompleteExitCall()
{
	if (!bCallStarted || bCallFailed || bExitReady)
	{
		return;
	}

	bExitReady = true;
	if (IsValid(EscapeTimerWidget))
	{
		EscapeTimerWidget->ShowArrival();
	}
	// 버튼의 대기만 종료하며 스포너의 예약 소환과 남은 몬스터는 유지한다.
	GetWorldTimerManager().ClearTimer(ExitOpenTimerHandle);
	StopWaitingSequence();
	OnExitReady();
	UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(this,
		UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, ExitReadyTextRow), ExitReadyEffectRow);
}

void AMetropiaExitCallButtonActor::OnWaveSpawnFailed(FName Reason)
{
	if (!bCallStarted || bExitReady)
	{
		return;
	}

	bCallFailed = true;
	RemoveEscapeTimer();
	StopWaitingSequence();
	GetWorldTimerManager().ClearTimer(ExitOpenTimerHandle);
	UE_LOG(LogTemp, Warning, TEXT("Exit call %s failed: %s"), *GetName(), *Reason.ToString());
}

void AMetropiaExitCallButtonActor::StartWaitingSequence()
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

void AMetropiaExitCallButtonActor::StopWaitingSequence()
{
	ULevelSequencePlayer* Player = ActiveWaitingSequencePlayer;
	ActiveWaitingSequencePlayer = nullptr;
	if (IsValid(Player))
	{
		// 정지 시 상태 복원 여부는 시퀀스의 완료 설정을 따른다.
		Player->Stop();
	}
}

bool AMetropiaExitCallButtonActor::HasExitCallTimeLimit() const
{
	return ActiveCompletionCondition != EMetropiaExitCompletionCondition::AllEnemiesDead;
}

double AMetropiaExitCallButtonActor::GetExitCallRemainingTime() const
{
	if (!bCallStarted || bExitReady || bCallFailed || !HasExitCallTimeLimit() || !GetWorld())
	{
		return 0.0;
	}
	return FMath::Max(0.0, ExitCallEndTime - GetWorld()->GetTimeSeconds());
}

void AMetropiaExitCallButtonActor::ShowEscapeTimer(AActor* Interactor)
{
	if (IsActorBeingDestroyed() || bCallFailed)
	{
		return;
	}
	const APawn* Pawn = Cast<APawn>(Interactor);
	APlayerController* PlayerController = Pawn ? Cast<APlayerController>(Pawn->GetController())
		: UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return;
	}
	RemoveEscapeTimer();
	UClass* WidgetClass = EscapeTimerWidgetClass.Get();
	if (!IsValid(WidgetClass) || WidgetClass->HasAnyClassFlags(CLASS_Abstract))
	{
		UE_LOG(LogTemp, Warning, TEXT("탈출 타이머 위젯 블루프린트를 지정해야 합니다: %s"), *GetName());
		return;
	}
	EscapeTimerWidget = CreateWidget<UMetropiaEscapeTimerWidget>(PlayerController, WidgetClass);
	if (IsValid(EscapeTimerWidget))
	{
		EscapeTimerWidget->AddToPlayerScreen(20);
		EscapeTimerWidget->StartCountdown(this);
		if (bExitReady)
		{
			EscapeTimerWidget->ShowArrival();
		}
	}
}

void AMetropiaExitCallButtonActor::RemoveEscapeTimer()
{
	if (IsValid(EscapeTimerWidget))
	{
		EscapeTimerWidget->CancelCountdown();
	}
	EscapeTimerWidget = nullptr;
}
