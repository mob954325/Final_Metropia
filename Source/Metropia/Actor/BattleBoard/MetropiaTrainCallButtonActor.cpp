/*
* [261029] 자동 도착 액터(AutoArrival)를 지정하면 호출과 동시에 몬스터 열차를 움직이고, 웨이브와 열차 몬스터를 모두 처치해야 TargetTrain이 도착
* [261029] TargetTrain 도착 시점에 스크린도어를 여는 옵션(bOpenScreenDoorOnArrival) 추가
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
#include "Metropia/Actor/Environment/MetropiaTrainAutoArrivalActor.h"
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
	GetWorldTimerManager().ClearTimer(PassengerClearTimerHandle);
	UnbindWaveSpawner();
	UnbindAutoArrival();
	UnbindTrainArrival();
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

	AMetropiaTrainAutoArrivalActor* PassengerTrain = GetUsableAutoArrival();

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
		bWaveCleared = false;
		bPassengersCleared = !IsValid(PassengerTrain); // 몬스터 열차가 없으면 기다릴 몬스터가 없다.
		BoundWaveSpawner->ActivateSpawner(Cast<AMetropiaCharacter>(Interactor));
		if (bCallFailed || BoundWaveSpawner->GetSpawnerState() == EMetropiaSpawnerState::Failed)
		{
			bCallStarted = false;
			return false;
		}

		// 웨이브가 정상 시작된 뒤에 몬스터 열차를 함께 출발시킨다.
		if (IsValid(PassengerTrain))
		{
			StartPassengerTrain(PassengerTrain);
		}

		if (!bWaveCompleted)
		{
			UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(this,
				UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(this, CallWarningTextRow), CallWarningEffectRow);
			ShowTrainWaitingMessage(Interactor);
			StartWaitingSequence();
		}
	}
	else if (IsValid(PassengerTrain))
	{
		// 웨이브 없이 몬스터 열차만 있으면 웨이브 조건은 처음부터 충족이다.
		bCallStarted = true;
		bCallFailed = false;
		bWaveCompleted = false;
		bWaveCleared = true;
		bPassengersCleared = false;
		StartPassengerTrain(PassengerTrain);
		if (!bWaveCompleted)
		{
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
	GetWorldTimerManager().ClearTimer(PassengerClearTimerHandle);
	UnbindAutoArrival();
	RemoveEscapeTimer();
	StopWaitingSequence();
}

void AMetropiaTrainCallButtonActor::OnWaveComplete()
{
	if (!bCallStarted || bCallFailed || bWaveCompleted)
	{
		return;
	}
	bWaveCleared = true;
	TryCompleteCall();
}

void AMetropiaTrainCallButtonActor::OnPassengersCleared()
{
	if (!bCallStarted || bCallFailed || bWaveCompleted)
	{
		return;
	}
	bPassengersCleared = true;
	TryCompleteCall();
}

void AMetropiaTrainCallButtonActor::OnPassengerClearTimeout()
{
	if (bPassengersCleared)
	{
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("TrainCall %s: %.1f초 안에 AutoArrival 몬스터를 처치하지 못해 처치한 것으로 보고 열차를 부른다."), *GetName(), PassengerClearTimeout);
	OnPassengersCleared();
}

AMetropiaTrainAutoArrivalActor* AMetropiaTrainCallButtonActor::GetUsableAutoArrival()
{
	if (!IsValid(AutoArrival))
	{
		return nullptr;
	}

	if (!IsValid(AutoArrival->TargetTrain))
	{
		UE_LOG(LogTemp, Warning, TEXT("TrainCall %s: AutoArrival %s의 TargetTrain이 비어 있어 무시한다."), *GetName(), *AutoArrival->GetName());
		return nullptr;
	}

	if (AutoArrival->TargetTrain == TargetTrain)
	{
		UE_LOG(LogTemp, Warning, TEXT("TrainCall %s: AutoArrival %s의 TargetTrain이 이 버튼의 TargetTrain과 같아 무시한다. 몬스터 열차는 다른 열차여야 한다."),
			*GetName(), *AutoArrival->GetName());
		return nullptr;
	}

	return AutoArrival;
}

void AMetropiaTrainCallButtonActor::StartPassengerTrain(AMetropiaTrainAutoArrivalActor* PassengerTrain)
{
	UnbindAutoArrival();
	BoundAutoArrival = PassengerTrain;
	PassengerTrain->OnPassengersCleared.AddUniqueDynamic(this, &ThisClass::OnPassengersCleared);

	if (!PassengerTrain->StartAutoArrival())
	{
		// 이미 진행 중이거나 한 번만 실행하는 설정이 소진된 경우에도 호출이 멈추지 않도록 몬스터 열차 조건은 건너뛴다.
		UE_LOG(LogTemp, Warning, TEXT("TrainCall %s: AutoArrival %s를 시작하지 못해 몬스터 열차 조건은 건너뛴다."), *GetName(), *PassengerTrain->GetName());
		UnbindAutoArrival();
		bPassengersCleared = true;
		TryCompleteCall();
		return;
	}

	// 소환한 몬스터가 없으면 시작 직후 이미 처치된 것으로 알려져 호출이 끝났을 수 있다.
	if (!bPassengersCleared && PassengerClearTimeout > 0.f)
	{
		GetWorldTimerManager().SetTimer(PassengerClearTimerHandle, this, &ThisClass::OnPassengerClearTimeout, PassengerClearTimeout, false);
	}
}

void AMetropiaTrainCallButtonActor::UnbindAutoArrival()
{
	if (IsValid(BoundAutoArrival))
	{
		BoundAutoArrival->OnPassengersCleared.RemoveDynamic(this, &ThisClass::OnPassengersCleared);
	}
	BoundAutoArrival = nullptr;
}

void AMetropiaTrainCallButtonActor::OnTargetTrainArrived()
{
	UnbindTrainArrival();
	PlayTrainLight(false);
	PlayTrainOpen(false);
}

void AMetropiaTrainCallButtonActor::UnbindTrainArrival()
{
	if (IsValid(TargetTrain))
	{
		TargetTrain->OnTrainArrived.RemoveDynamic(this, &ThisClass::OnTargetTrainArrived);
	}
}

// 웨이브 전멸과 몬스터 열차 처치가 모두 충족되면 열차를 부르는 절차를 시작한다.
void AMetropiaTrainCallButtonActor::TryCompleteCall()
{
	if (!bCallStarted || bCallFailed || bWaveCompleted || !bWaveCleared || !bPassengersCleared)
	{
		return;
	}
	bWaveCompleted = true;
	GetWorldTimerManager().ClearTimer(PassengerClearTimerHandle);
	UnbindAutoArrival();
	StopWaitingSequence();

	if (!IsValid(TargetTrain))
	{
		return;
	}

	ShowTrainReadyMessage();

	// 도착 기준으로 스크린도어를 열면 TargetTrain이 도착해 문이 열리는 순간 PlayTrainOpen을 부른다.
	if (bOpenScreenDoorOnArrival)
	{
		TargetTrain->OnTrainArrived.AddUniqueDynamic(this, &ThisClass::OnTargetTrainArrived);
	}

	if (TrainArriveDelay <= 0.f)
	{
		OnWaveCompleteTimerEnd();
		return;
	}

	// 바로 열지 않고 일정 시간 뒤에 빛이 꺼지며 열린다.	
	PlayTrainLight(true);
	
	// 문 열기 타이머 (도착 기준으로 여는 경우에는 OnTargetTrainArrived가 연다.)
	if (!bOpenScreenDoorOnArrival)
	{
		GetWorldTimerManager().SetTimer(
			DoorSequenceTimerHandle,
			this,
			&ThisClass::DoorSequenceTimerEnd,
			DoorOpenDelay,
			false);
	}
	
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
