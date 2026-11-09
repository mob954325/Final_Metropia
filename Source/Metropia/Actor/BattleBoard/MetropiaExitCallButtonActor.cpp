/*
* [261104] 경고와 준비 알림에 호출기별 추가 화면 오프셋 전달
* @date 2026-11-04
*/
/*
* [261104] 탈출 준비 알림도 화면 고정 그라데이션과 DT 효과 경로 사용
* @date 2026-11-04
*/
/*
* [261104] 호출 경고 문구를 액터 위치 대신 화면 중앙 위쪽에 고정
* @date 2026-11-04
*/
/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
* [261023] 스포너가 없으면 경고 로그 후 즉시 OnExitReady 호출
* [261023] bUseTimerAndWarningWidgets가 false면 탈출 타이머 위젯과 호출 경고 알림 생략
* [261023] bUseExitReadyNotice가 false면 탈출 준비 알림 생략
*/
// @date 2026-10-23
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
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"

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
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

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

bool AMetropiaExitCallButtonActor::BindWaveSpawner()
{
	UnbindWaveSpawner();
	TSet<AMetropiaEnemySpawnerActor*> Visited;
	for (AMetropiaEnemySpawnerActor* Spawner = WaveSpawner; IsValid(Spawner); Spawner = Spawner->GetNextSpawner())
	{
		if (Visited.Contains(Spawner))
		{
			BoundWaveSpawners.Reset();
			return false;
		}
		Visited.Add(Spawner);
		BoundWaveSpawners.Add(Spawner);
	}

	BoundWaveSpawner = WaveSpawner;
	for (AMetropiaEnemySpawnerActor* Spawner : BoundWaveSpawners)
	{
		Spawner->OnAllSpawnedEnemyDead.AddUniqueDynamic(this, &ThisClass::OnWaveComplete);
		Spawner->OnSpawnFailed.AddUniqueDynamic(this, &ThisClass::OnWaveSpawnFailed);
	}
	return true;
}

void AMetropiaExitCallButtonActor::UnbindWaveSpawner()
{
	for (AMetropiaEnemySpawnerActor* Spawner : BoundWaveSpawners)
	{
		if (IsValid(Spawner))
		{
			Spawner->OnAllSpawnedEnemyDead.RemoveDynamic(this, &ThisClass::OnWaveComplete);
			Spawner->OnSpawnFailed.RemoveDynamic(this, &ThisClass::OnWaveSpawnFailed);
		}
	}
	BoundWaveSpawners.Reset();
	BoundWaveSpawner = nullptr;
}

bool AMetropiaExitCallButtonActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || !IsValid(Interactor) || bCallStarted || bExitReady)
	{
		return false;
	}

	if (!IsValid(WaveSpawner))
	{
		// 스포너가 없으면 기다릴 웨이브가 없으므로 즉시 탈출 준비를 완료한다.
		UE_LOG(LogTemp, Warning, TEXT("Exit call %s has no wave spawner; opening immediately."), *GetName());
		ActiveCompletionCondition = CompletionCondition;
		bCallFailed = false;
		bCallStarted = true;
		CompleteExitCall();
		ShowEscapeTimer(Interactor);
		UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractionSFXID, GetActorLocation());
		return true;
	}

	if (WaveSpawner->GetSpawnerState() != EMetropiaSpawnerState::Inactive)
	{
		return false;
	}

	if (CompletionCondition != EMetropiaExitCompletionCondition::AllEnemiesDead &&
		(!FMath::IsFinite(ExitOpenDelay) || ExitOpenDelay < 0.f))
	{
		return false;
	}

	if (!BindWaveSpawner())
	{
		UE_LOG(LogTemp, Warning, TEXT("Exit call %s has a cyclic wave spawner chain."), *GetName());
		return false;
	}
	ActiveCompletionCondition = CompletionCondition;
	bCallFailed = false;
	// 활성화 중 실패 이벤트가 즉시 발생할 수 있으므로 먼저 호출 상태를 기록한다.
	bCallStarted = true;
	for (AMetropiaEnemySpawnerActor* Spawner : BoundWaveSpawners)
	{
		if (Spawner->GetSpawnerState() == EMetropiaSpawnerState::Failed)
		{
			OnWaveSpawnFailed(TEXT("WaveAlreadyFailed"));
			bCallStarted = false;
			return false;
		}
	}
	BoundWaveSpawner->ActivateSpawner(Cast<AMetropiaCharacter>(Interactor));
	if (bCallFailed || BoundWaveSpawner->GetSpawnerState() == EMetropiaSpawnerState::Failed)
	{
		bCallStarted = false;
		return false;
	}

	// 즉시 완료되는 호출에는 대기 연출을 시작하지 않는다.
	if (!bExitReady && (ActiveCompletionCondition == EMetropiaExitCompletionCondition::AllEnemiesDead || ExitOpenDelay > 0.f))
	{
		if (bUseTimerAndWarningWidgets)
		{
			UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(this,
				UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, CallWarningTextRow), CallWarningEffectRow, true, NoticeScreenOffset);
		}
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
	if (!bCallStarted || bCallFailed || bExitReady ||
		ActiveCompletionCondition == EMetropiaExitCompletionCondition::TimeElapsed || BoundWaveSpawners.IsEmpty())
	{
		return;
	}

	// 진행 임계값과 무관하게 미시작 웨이브, 남은 소환 및 이전 웨이브의 생존 적까지 확인한다.
	for (AMetropiaEnemySpawnerActor* Spawner : BoundWaveSpawners)
	{
		if (!IsValid(Spawner) || !Spawner->AreAllPlannedEnemiesDead())
		{
			return;
		}
	}
	CompleteExitCall();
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
	if (bUseExitReadyNotice)
	{
		UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(this,
			UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, ExitReadyTextRow), ExitReadyEffectRow, true, NoticeScreenOffset);
	}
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
	if (IsActorBeingDestroyed() || bCallFailed || !bUseTimerAndWarningWidgets)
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
