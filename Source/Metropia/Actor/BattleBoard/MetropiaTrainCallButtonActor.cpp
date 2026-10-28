/*
* [261026] 열차 진입 안내를 월드 알림 대신 탈출 타이머 박스에 표시, 호출 대기 문구 추가(KAN-1057)
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
*/
// @date 2026-10-23
/*
* [261006] 호출 성공 시 경고 알림, 웨이브 완료 시 열차 진입 안내 실행
* [261006] 하드코딩 문구를 제거하고 문구 DT RowName 정적 조회로 변경
* @date 2026-10-06
*/
#include "MetropiaTrainCallButtonActor.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"

#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"

#include "Metropia/Actor/Environment/MetropiaEnemySpawnerActor.h"
#include "Metropia/Actor/Environment/MetropiaTrainArea.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaInteractionNoticeFunctionLibrary.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/UI/Battle/Escape/MetropiaEscapeTimerWidget.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AMetropiaTrainCallButtonActor::AMetropiaTrainCallButtonActor()
{
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FClassFinder<UMetropiaEscapeTimerWidget> EscapeTimerClassFinder(
		TEXT("/Game/Blueprints/UI/Battle/EscapeTimer/WBP_EscapeTimer"));
	if (EscapeTimerClassFinder.Succeeded())
	{
		EscapeTimerWidgetClass = EscapeTimerClassFinder.Class;
	}
	
	
}

void AMetropiaTrainCallButtonActor::BeginPlay()
{
	Super::BeginPlay();
	BindWaveSpawner();
}

void AMetropiaTrainCallButtonActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopWaitingSequence();
	RemoveEscapeTimer();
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
			ShowTrainWaitingMessage(Interactor);
			StartWaitingSequence();
		}
	}
	else
	{
		bCallStarted = true;
		TargetTrain->MoveToButtonPoint();
		ShowTrainReadyMessage(Interactor);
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
	RemoveEscapeTimer();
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

	ShowTrainReadyMessage();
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

UMetropiaEscapeTimerWidget* AMetropiaTrainCallButtonActor::CreateEscapeTimer(AActor* Interactor)
{
	if (IsActorBeingDestroyed())
	{
		return nullptr;
	}
	const APawn* Pawn = Cast<APawn>(Interactor);
	APlayerController* PlayerController = Pawn ? Cast<APlayerController>(Pawn->GetController())
		: UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return nullptr;
	}
	UClass* WidgetClass = EscapeTimerWidgetClass.Get();
	if (!IsValid(WidgetClass) || WidgetClass->HasAnyClassFlags(CLASS_Abstract))
	{
		UE_LOG(LogTemp, Warning, TEXT("열차 호출 안내 위젯 블루프린트를 지정해야 합니다: %s"), *GetName());
		return nullptr;
	}
	RemoveEscapeTimer();
	EscapeTimerWidget = CreateWidget<UMetropiaEscapeTimerWidget>(PlayerController, WidgetClass);
	if (IsValid(EscapeTimerWidget))
	{
		EscapeTimerWidget->AddToPlayerScreen(20);
	}
	return EscapeTimerWidget;
}

void AMetropiaTrainCallButtonActor::ShowTrainWaitingMessage(AActor* Interactor)
{
	if (UMetropiaEscapeTimerWidget* Widget = CreateEscapeTimer(Interactor))
	{
		Widget->StartMessage(NSLOCTEXT("MetropiaTrainCall", "Waiting", "지하철이 오고 있습니다"));
	}
}

void AMetropiaTrainCallButtonActor::ShowTrainReadyMessage(AActor* Interactor)
{
	// 박스가 이미 닫혔거나 처음부터 없으면(웨이브 없이 바로 오는 호출 등) 로컬 플레이어 화면에 새로 띄운다.
	FText ReadyText = UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, TrainReadyTextRow);
	if (ReadyText.IsEmpty())
	{
		ReadyText = NSLOCTEXT("MetropiaTrainCall", "Ready", "열차가 들어오고 있습니다");
	}
	UMetropiaEscapeTimerWidget* Widget = IsValid(EscapeTimerWidget) && EscapeTimerWidget->IsInViewport()
		? EscapeTimerWidget.Get() : nullptr;
	if (!Widget)
	{
		// 새 박스는 숫자 줄부터 숨겨야 도착 표시가 "00 : 00 : 00"과 함께 뜨지 않는다.
		Widget = CreateEscapeTimer(Interactor);
		if (!IsValid(Widget))
		{
			return;
		}
		Widget->StartMessage(ReadyText);
	}
	Widget->ShowArrivalMessage(ReadyText);
}

void AMetropiaTrainCallButtonActor::RemoveEscapeTimer()
{
	if (IsValid(EscapeTimerWidget))
	{
		EscapeTimerWidget->CancelCountdown();
	}
	EscapeTimerWidget = nullptr;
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
