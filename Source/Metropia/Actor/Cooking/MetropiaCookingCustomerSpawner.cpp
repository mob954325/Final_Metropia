/*
* [261106] 벽 교체 비용 차감 후 AdditionalGoalApplied 퀘스트 플로우 이벤트 통지
* [261106] 실제 라운드 종료 콜백 수신과 중복 차단 로그 추가
* [261106] 손님 정리 후 결과창을 표시하기 전에 영업 종료 정산과 퀘스트 판정 통지
* @date 2026-11-06
* [261105] 손님 호버 외곽선 후처리를 레벨 시작 때 카메라에 미리 붙임(KAN-1131)
* @date 2026-11-05
*/
/*
* [261103] 추가 목표 연출(벽 교체) 처리 시 소지금에서 AdditionalTargetMoney를 한 번 차감(ChargeAdditionalGoalCost)
* [261103] 두 번째 방문부터 영업 종료 전까지 RevisitExitBlockingVolume으로 엘리베이터 진입 차단(UpdateRevisitExitBlocking)
*/
/*
* [261027] 결과창·종료 연출 중 영업 안내 표시를 차단하고 포커스 해제 반영
* [261027] 영업 안내 숨김 전에 애니메이션 정지·복원 처리
* @date 2026-10-27
*/
/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
*/
// @date 2026-10-23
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
* [261020] 안내 위젯(BP_InteractionActionWidget)에 키 행과 문장 전달
* [261020] TableActors 배열 순서대로 테이블 표시 번호를 1부터 초기화
* [261020] 첫 영업은 FirstStartTiming, 이후 영업은 기존 필드의 영업 시간/스폰 간격을 적용(GetActiveTiming)
* [261021] ShutterActors 배열의 가게 셔터를 시작 시 활성화, 영업 시작 시 비활성화하고 영업 종료 버튼 후 재생하는 시퀀스에서 활성화
* [261021] 결과창의 영업 종료 버튼 후 RoundEndSequenceActor/GameSuccessSequenceActor를 재생하고 끝나면 게임 완료 위젯 표시
* [261021] bSkipFirstVisitRestriction이 켜져 있으면 시작 시 가게 셔터를 비활성화
* [261021] 영업 후 첫 셔터 활성화에서 플레이어를 ShutterTeleportPoint로 순간이동(TeleportPlayerToShutterPoint)
* [261021] 레벨 시작 시 셔터가 활성화되면 다음 프레임에 플레이어를 순간이동(TeleportPlayerToShutterPointNextFrame)
* [261021] 요리 레벨 첫 방문이 아니면 시작 시 가게 셔터를 비활성화(이때는 순간이동도 하지 않음)
* [261022] 목표액 도달 시 셔터를 켜지 않고 완료 대기, 스포너 상호작용 시 GameSuccessSequenceActor 재생 후 진행 초기화.
*          게임 완료 위젯은 시퀀스 이벤트가 ShowGameCompletedWidget으로 표시하고, 시퀀스가 없을 때만 코드가 표시
* [261022] 게임 완료 대기 중 안내 문장을 GameClearGuideText("간판달기")로 바꿈(GetActiveGuideText)
*/

#include "MetropiaCookingCustomerSpawner.h"
#include "MetropiaCookingCameraPostProcess.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"
#include "Metropia/Quest/MetropiaQuestLog.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"

#include "MeropiaCookingCustomerTableActor.h"
#include "MetropiaCookingShutterActor.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "LevelSequence.h"
#include "MovieScene.h"
#include "MovieSceneBinding.h"
#include "MovieSceneObjectBindingID.h"
#include "Tracks/MovieSceneMaterialTrack.h"
#include "Sections/MovieSceneComponentMaterialParameterSection.h"
#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SphereComponent.h"
#include "Engine/GameInstance.h"
#include "Components/SplineComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/BlockingVolume.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/AI/MetropiaCustomerAIController.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionActionWidget.h"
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
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

	PrimaryActorTick.bCanEverTick = false;	
	
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;
	
	TriggerSphere = CreateDefaultSubobject<USphereComponent>("TriggerSphere");
	TriggerSphere->SetupAttachment(RootSceneComponent);
	
	GuideWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("GuideWidgetComponent"));
	GuideWidgetComponent->SetupAttachment(RootSceneComponent);

	AdditionalGoalGuideText = NSLOCTEXT("MetropiaCookingCustomerSpawner", "AdditionalGoalGuideText", "가게 꾸미기");
	GameClearGuideText = NSLOCTEXT("MetropiaCookingCustomerSpawner", "GameClearGuideText", "간판달기");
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
	// GameInstance가 없는 월드(자동화 테스트 등)에서도 BeginPlay가 동작해야 한다.
	UGameInstance* OwningGameInstance = GetGameInstance();
	UMetropiaGameProgressSubsystem* ProgressSubsystem = IsValid(OwningGameInstance)
		? OwningGameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>() : nullptr;

	// 게임 완료가 확정된 채 레벨에 들어오면 완료 연출을 기다린다. 이때는 셔터를 켜지 않는다.
	RestoreGoalProgress();
	if (IsValid(ProgressSubsystem))
	{
		ProgressSubsystem->OnProgressReset.AddUObject(this, &ThisClass::HandleProgressReset);
	}

	// 첫 방문이 아니면 셔터를 꺼 둔 채 시작한다. 방문 횟수를 알 수 없거나 아직 기록 전이면 켠다.
	const bool bLaterVisit = IsValid(ProgressSubsystem) && ProgressSubsystem->GetCookingLevelVisitCount() > 1;
	// 셔터가 활성화된 채 시작하면 플레이어를 셔터 지점으로 옮긴다. 폰이 아직 없을 수 있어 다음 프레임에 옮긴다.
	const bool bShuttersActiveAtStart = !bGameClearPending && !bAdditionalGoalPending && !bSkipFirstVisitRestriction && !bLaterVisit;
	UpdateRevisitExitBlocking();
	SetShuttersActive(bShuttersActiveAtStart);
	if (bShuttersActiveAtStart)
	{
		TeleportPlayerToShutterPointNextFrame();
	}

	ApplyGuideContent();

	if (IsValid(ProgressSubsystem))
	{
		int32 visitCount = ProgressSubsystem->GetCookingLevelVisitCount();
		if (visitCount == 1 && !bSkipFirstVisitRestriction && !bGameClearPending && !bAdditionalGoalPending) // 최초 시작 시 조작 비활성화 (디버그 플래그로 우회 가능)
		{
			SetActiveGuideWidget(false);
			bIsActiveInteract = false;
		}
	}

	// 손님 호버 외곽선 후처리를 레벨 시작 때 카메라에 미리 붙인다. 장사 중 첫 호버에서 화면 가장자리가 번쩍이던 문제. ( 261105 : KAN-1131 )
	for (const TSubclassOf<AMetropiaCookingCustomerCharacter>& Class : { CustomerClass, SecondCustomerClass })
	{
		if (const AMetropiaCookingCustomerCharacter* DefaultCustomer = Class ? Class->GetDefaultObject<AMetropiaCookingCustomerCharacter>() : nullptr)
		{
			MetropiaCookingCameraPostProcess::WarmUp(this, DefaultCustomer->GetHoverOutlinePostProcess());
		}
	}

	Super::BeginPlay();
}

void AMetropiaCookingCustomerSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* Instance = GetGameInstance())
	{
		if (UMetropiaGameProgressSubsystem* Progress = Instance->GetSubsystem<UMetropiaGameProgressSubsystem>())
		{
			Progress->OnProgressReset.RemoveAll(this);
		}
	}
	GetWorldTimerManager().ClearTimer(SpawnStopTimer);
	SetRoundBlockingEnabled(false);
	if (IsValid(GoalBlockingActor))
	{
		GoalBlockingActor->SetActorEnableCollision(false);
	}
	if (IsValid(RevisitExitBlockingVolume))
	{
		RevisitExitBlockingVolume->SetActorEnableCollision(false);
	}
	StopExitSequence();
	Super::EndPlay(EndPlayReason);
}

void AMetropiaCookingCustomerSpawner::SetShuttersActive(bool bActive)
{	
	// 가게 셔터는 영업 전에 활성화되어 있고 영업 중에만 비활성화된다.
	// 첫 방문 제한을 건너뛰는 디버그 플래그가 켜져 있거나 첫 방문이 아니면 시작 시에는 비활성화해 둔다. 영업 종료 후에는 정상적으로 활성화된다.
	for (const TObjectPtr<AMetropiaCookingShutterActor>& Shutter : ShutterActors)
	{
		if (IsValid(Shutter.Get()))
		{
			Shutter->SetShutterActive(bActive);
		}
	}
}

void AMetropiaCookingCustomerSpawner::ActivateShutters()
{
	// 영업 후 첫 활성화에서만 옮긴다. 셔터의 충돌이 켜지기 전에 옮겨 플레이어가 셔터에 끼지 않게 한다.
	if (bShutterTeleportPending)
	{
		bShutterTeleportPending = false;
		TeleportPlayerToShutterPoint();
	}

	SetShuttersActive(true);
}

void AMetropiaCookingCustomerSpawner::TeleportPlayerToShutterPoint()
{
	if (!IsValid(ShutterTeleportPoint))
	{
		return;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!IsValid(PlayerPawn))
	{
		return;
	}

	// 캐릭터는 캡슐 중심 기준이라 지점이 바닥에 놓여 있어도 바닥에 파묻히지 않게 반높이만큼 올린다.
	FVector TargetLocation = ShutterTeleportPoint->GetActorLocation();
	const ACharacter* PlayerCharacter = Cast<ACharacter>(PlayerPawn);
	if (IsValid(PlayerCharacter) && IsValid(PlayerCharacter->GetCapsuleComponent()))
	{
		TargetLocation.Z += PlayerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}

	// SetActorLocation은 스윕/인크로치먼트 보정 없이 위치만 덮어쓰므로 TeleportTo를 쓴다. 회전은 조작 기준이라 유지한다.
	if (!PlayerPawn->TeleportTo(TargetLocation, PlayerPawn->GetActorRotation()))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("MetropiaCookingCustomerSpawner : TeleportTo failed, location may be blocked. Location=%s Pawn=%s"),
			*TargetLocation.ToString(), *GetNameSafe(PlayerPawn));
		return;
	}

	// 이전 위치의 속도가 남아 목적지에서 미끄러지지 않게 한다.
	if (IsValid(PlayerCharacter) && IsValid(PlayerCharacter->GetCharacterMovement()))
	{
		PlayerCharacter->GetCharacterMovement()->StopMovementImmediately();
	}
}

void AMetropiaCookingCustomerSpawner::TeleportPlayerToShutterPointNextFrame()
{
	if (!IsValid(ShutterTeleportPoint))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		// 블루프린트 BeginPlay 등에서 영업을 이미 시작했다면 셔터가 꺼져 있으므로 옮기지 않는다.
		if (!bRoundActive)
		{
			TeleportPlayerToShutterPoint();
		}
	}));
}

void AMetropiaCookingCustomerSpawner::DeactivateShutters()
{
	SetShuttersActive(false);
}

void AMetropiaCookingCustomerSpawner::UpdateGoalBlocking()
{
	if (IsValid(GoalBlockingActor))
	{
		// 일반 종료 연출은 차단하지 않고, 두 목표를 연속 재생할 때는 마지막까지 유지한다.
		GoalBlockingActor->SetActorEnableCollision(bAdditionalGoalPending || bGameClearPending || bAdditionalGoalSequencePlaying);
	}
}

void AMetropiaCookingCustomerSpawner::UpdateRevisitExitBlocking()
{
	if (!IsValid(RevisitExitBlockingVolume))
	{
		return;
	}

	// GameInstance가 없는 월드(자동화 테스트 등)나 방문 기록 전에는 첫 방문처럼 막지 않는다.
	UGameInstance* OwningGameInstance = GetGameInstance();
	const UMetropiaGameProgressSubsystem* ProgressSubsystem = IsValid(OwningGameInstance)
		? OwningGameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>() : nullptr;
	const bool bLaterVisit = IsValid(ProgressSubsystem) && ProgressSubsystem->GetCookingLevelVisitCount() > 1;

	// 볼륨의 기존 충돌 프로필은 유지하고 액터 충돌만 켜고 끈다.
	RevisitExitBlockingVolume->SetActorEnableCollision(bLaterVisit && !bCookingEndedThisVisit);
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
	
	if (bRoundActive || bSpawningActive || bExitSequencePlaying
		|| (IsValid(ResultWidget) && ResultWidget->IsInViewport()))
	{
		return false;
	}

	if (!bIsActiveInteract)
	{
		return false;
	}

	// 목표액을 달성했다면 영업 대신 게임 완료 연출을 재생한다.
	if (bGameClearPending || bAdditionalGoalPending)
	{
		StartPendingGoalSequences();
		SetActiveGuideWidget(false);
		UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractSoundID, GetActorLocation());
		return true;
	}

	// 영업이 끝난 방문에서는 장사를 다시 시작하지 않는다. 목표 연출 분기는 위에서 이미 처리했다.
	if (bCookingEndedThisVisit)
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
	// 영업이 끝난 방문에서는 목표 연출 대기 중일 때만 안내를 띄운다.
	// TODO: 영업 종료 후 장사가 막혀 있다는 안내 문구는 여기(SetActiveGuideWidget 호출 직전)에서 표시한다.
	const bool bGoalPending = bGameClearPending || bAdditionalGoalPending;
	const bool bCanInteract = IsValid(Interactor) && bIsActiveInteract
		&& !bRoundActive && !bSpawningActive && !bExitSequencePlaying
		&& (!bCookingEndedThisVisit || bGoalPending)
		&& !(IsValid(ResultWidget) && ResultWidget->IsInViewport());
	SetActiveGuideWidget(bFocused && bCanInteract);
}

void AMetropiaCookingCustomerSpawner::StartSpawning()
{
	UWorld* World = GetWorld();
	if (!World || bRoundActive || bSpawningActive || bExitSequencePlaying || bGameClearPending || bAdditionalGoalPending
		|| bCookingEndedThisVisit
		|| (IsValid(ResultWidget) && ResultWidget->IsInViewport()))
	{
		return;
	}

	bRoundActive = true;
	bSpawningActive = true;
	bSpawnTimeElapsed = false;
	SetRoundBlockingEnabled(true);
	DeactivateShutters();
	bShutterTeleportPending = true;
	NotifyLaneMove(true);

	// 테이블과 라운드 기록 초기화
	ClearTable();
	ClearScores();
	LastWaitLineIndex = 0;
	
	// 이번 장사에 적용할 값을 한 번 읽어 영업 시간과 첫 스폰 방식에 쓴다.
	ActiveSpawnTiming = GetActiveTiming();
	const FMetropiaCookingSpawnTiming Timing = ActiveSpawnTiming;
	// 시작 알림에서 다른 처리가 실행되기 전에 첫 영업을 기록한다. 방문 횟수는 변경하지 않는다.
	if (UGameInstance* Instance = GetGameInstance())
	{
		if (UMetropiaGameProgressSubsystem* Progress = Instance->GetSubsystem<UMetropiaGameProgressSubsystem>())
		{
			Progress->MarkCookingBusinessStarted();
		}
	}
	const float Duration = FMath::Max(0.0f, Timing.SpawnDuration);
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
	
	// 영업 종료 타이머는 유지하고 신규 손님을 받을 시간만 따로 제한한다.
	const float SpawnTime = Duration - FMath::Max(0.0f, SpawnStopRemainingSeconds);
	if (SpawnTime <= 0.0f)
	{
		HandleSpawnTimeElapsed();
		return;
	}
	World->GetTimerManager().SetTimer(SpawnStopTimer,
		this, &ThisClass::HandleSpawnTimeElapsed, SpawnTime, false);

	if (Timing.bSpawnFirstCustomerImmediately)
	{
		SpawnNextCustomer();
	}
	else
	{
		ScheduleNextSpawn();
	}
}

void AMetropiaCookingCustomerSpawner::HandleSpawnTimeElapsed()
{
	bSpawnTimeElapsed = true;
	StopSpawning();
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

/**
 * @brief 지금 장사에 적용할 영업 시간/스폰 간격을 고른다.
 * @details 방문 횟수와 관계없이 첫 영업이면 FirstStartTiming, 그렇지 않으면 기존 필드 값을 쓴다.
 *			선택한 값은 영업 시작 시 보관하여 첫 영업 기록 후에도 같은 스폰 간격을 유지한다.
 *			진행 정보를 얻을 수 없는 상황(테스트 등)은 기존 필드 값을 쓴다.
 */
FMetropiaCookingSpawnTiming AMetropiaCookingCustomerSpawner::GetActiveTiming() const
{
	const UGameInstance* OwningGameInstance = GetGameInstance();
	const UMetropiaGameProgressSubsystem* Progress = IsValid(OwningGameInstance)
		? OwningGameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>() : nullptr;
	if (IsValid(Progress) && !Progress->HasStartedCookingBusiness())
	{
		return FirstStartTiming;
	}

	FMetropiaCookingSpawnTiming SubsequentTiming;
	SubsequentTiming.SpawnDuration = SpawnDuration;
	SubsequentTiming.SpawnDelayMin = SpawnDelayMin;
	SubsequentTiming.SpawnDelayMax = SpawnDelayMax;
	SubsequentTiming.bSpawnFirstCustomerImmediately = bSpawnFirstCustomerImmediately;
	return SubsequentTiming;
}

float AMetropiaCookingCustomerSpawner::GetRandomSpawnDelay() const
{
	const FMetropiaCookingSpawnTiming& Timing = ActiveSpawnTiming;
	// 최솟값과 최댓값이 뒤집혀 설정되어도 동작하도록 정렬한다.
	const float MinDelay = FMath::Min(Timing.SpawnDelayMin, Timing.SpawnDelayMax);
	const float MaxDelay = FMath::Max(Timing.SpawnDelayMin, Timing.SpawnDelayMax);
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

UMetropiaCookingResultWidget* AMetropiaCookingCustomerSpawner::GetOrCreateResultWidget()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PlayerController)
		|| !PlayerController->IsLocalController()
		|| !ResultWidgetClass)
	{
		return nullptr;
	}

	if (!IsValid(ResultWidget))
	{
		ResultWidget = CreateWidget<UMetropiaCookingResultWidget>(PlayerController, ResultWidgetClass);
	}
	return ResultWidget;
}

void AMetropiaCookingCustomerSpawner::ShowResultWidget()
{
	APlayerController* PlayerController =
	UGameplayStatics::GetPlayerController(this, 0);

	// 위젯 설정
	if (!IsValid(GetOrCreateResultWidget()))
	{
		return;
	}
	// 영업 종료 버튼 후 종료 연출을 재생하기 위해 구독한다. 재사용되는 위젯에 중복 연결되지 않는다.
	ResultWidget->OnCookingExit.AddUniqueDynamic(this, &ThisClass::HandleResultExit);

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

void AMetropiaCookingCustomerSpawner::HandleResultExit(bool bGameCompleted, int32 TotalMoney)
{
	// 직전 연출이 남아 있으면 정리하고 새로 시작한다.
	StopExitSequence();
	if (const AMeropiaCookingGameMode* GameMode = GetWorld()->GetAuthGameMode<AMeropiaCookingGameMode>())
	{
		UMetropiaGameProgressSubsystem* Progress = GameMode->GetProgressSubsystem();
		if (IsValid(Progress))
		{
			if (TotalMoney >= GameMode->GetAdditionalTargetMoney())
			{
				Progress->MarkAdditionalGoalPending();
			}
			bAdditionalGoalPending = Progress->IsAdditionalGoalPending();
		}
	}

	// 목표액을 달성했다면 셔터를 활성화하는 종료 연출은 재생하지 않는다. 스포너와 상호작용하면 완료 연출을 재생한다.
	bGameClearPending = bGameCompleted || bGameClearPending;
	UpdateGoalBlocking();
	if (bGameClearPending || bAdditionalGoalPending)
	{
		ApplyGuideContent();
		return;
	}

	PendingExitSequenceSteps.Add(EExitSequenceStep::RoundEnd);
	PlayNextExitSequence();
}

bool AMetropiaCookingCustomerSpawner::PlayExitSequence(ALevelSequenceActor* SequenceActor)
{
	ULevelSequencePlayer* Player = IsValid(SequenceActor) ? SequenceActor->GetSequencePlayer() : nullptr;
	// 다른 호출자가 이미 재생 중인 시퀀스는 가져오거나 정지하지 않는다.
	if (!IsValid(Player) || !IsValid(Player->GetSequence()) || Player->IsPlaying() || Player->IsPaused())
	{
		return false;
	}

	// 결과창이 닫혀 있는 동안 새 영업이 시작되지 않도록 재생이 끝날 때까지 막는다.
	bExitSequencePlaying = true;
	ActiveExitSequencePlayer = Player;
	Player->OnFinished.AddUniqueDynamic(this, &ThisClass::HandleExitSequenceFinished);
	Player->OnStop.AddUniqueDynamic(this, &ThisClass::HandleExitSequenceFinished);
	Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Player->GetStartTime().Time, EUpdatePositionMethod::Jump));
	Player->Play();
	return true;
}

void AMetropiaCookingCustomerSpawner::StartGameClearSequence()
{
	if (bGameClearPending)
	{
		StartPendingGoalSequences();
	}
}

void AMetropiaCookingCustomerSpawner::StartPendingGoalSequences()
{
	if ((!bGameClearPending && !bAdditionalGoalPending) || bRoundActive || bExitSequencePlaying
		|| (IsValid(ResultWidget) && ResultWidget->IsInViewport()))
	{
		return;
	}

	if (bAdditionalGoalPending)
	{
		PendingExitSequenceSteps.Add(EExitSequenceStep::AdditionalGoal);
	}
	if (bGameClearPending)
	{
		PendingExitSequenceSteps.Add(EExitSequenceStep::GameSuccess);
	}
	PlayNextExitSequence();
}

void AMetropiaCookingCustomerSpawner::ShowGameCompletedWidget()
{
	// 완료 대기 상태로 레벨에 다시 들어온 경우에는 결과 위젯이 아직 없으므로 화면에 올리지 않고 만들어 쓴다.
	if (UMetropiaCookingResultWidget* Widget = GetOrCreateResultWidget())
	{
		Widget->ShowGameCompletedWidget();
	}
}

void AMetropiaCookingCustomerSpawner::HandleExitSequenceFinished()
{
	if (!bExitSequencePlaying)
	{
		return;
	}

	bExitSequencePlaying = false;
	if (ULevelSequencePlayer* Player = ActiveExitSequencePlayer)
	{
		Player->OnFinished.RemoveDynamic(this, &ThisClass::HandleExitSequenceFinished);
		Player->OnStop.RemoveDynamic(this, &ThisClass::HandleExitSequenceFinished);
	}
	ActiveExitSequencePlayer = nullptr;
	if (bAdditionalGoalSequencePlaying)
	{
		MarkAdditionalGoalProcessed();
	}
	bAdditionalGoalSequencePlaying = false;
	PlayNextExitSequence();
}

namespace
{
// 추가 목표 연출의 메시 바인딩과 머터리얼 슬롯을 그대로 사용한다.
void VisitGoalMaterials(ALevelSequenceActor* Actor,
	TFunctionRef<void(UMeshComponent*, int32, UMovieSceneComponentMaterialTrack*, FFrameTime)> Visitor)
{
	ULevelSequencePlayer* Player = IsValid(Actor) ? Actor->GetSequencePlayer() : nullptr;
	ULevelSequence* Sequence = IsValid(Actor) ? Actor->GetSequence() : nullptr;
	const UMovieScene* Scene = IsValid(Sequence) ? Sequence->GetMovieScene() : nullptr;
	if (!IsValid(Player) || !IsValid(Scene) || Scene->GetPlaybackRange().IsEmpty())
	{
		return;
	}
	const FFrameTime EndTime(Scene->GetPlaybackRange().GetUpperBoundValue() - 1);
	for (const FMovieSceneBinding& Binding : Scene->GetBindings())
	{
		const FMovieSceneObjectBindingID ID(UE::MovieScene::FFixedObjectBindingID(Binding.GetObjectGuid(), MovieSceneSequenceID::Root));
		for (UMovieSceneTrack* Track : Binding.GetTracks())
		{
			UMovieSceneComponentMaterialTrack* MaterialTrack = Cast<UMovieSceneComponentMaterialTrack>(Track);
			if (!MaterialTrack || MaterialTrack->GetMaterialInfo().MaterialType != EComponentMaterialType::IndexedMaterial)
			{
				continue;
			}
			for (UObject* Object : Player->GetBoundObjects(ID))
			{
				if (UMeshComponent* Mesh = Cast<UMeshComponent>(Object))
				{
					const FComponentMaterialInfo& Info = MaterialTrack->GetMaterialInfo();
					const int32 NamedSlot = Info.MaterialSlotName.IsNone() ? INDEX_NONE : Mesh->GetMaterialIndex(Info.MaterialSlotName);
					const int32 Slot = NamedSlot == INDEX_NONE ? Info.MaterialSlotIndex : NamedSlot;
					if (Slot >= 0 && Slot < Mesh->GetNumMaterials())
					{
						Visitor(Mesh, Slot, MaterialTrack, EndTime);
					}
				}
			}
		}
	}
}
}

void AMetropiaCookingCustomerSpawner::CacheAdditionalGoalMaterials()
{
	VisitGoalMaterials(AdditionalGoalSequenceActor, [this](UMeshComponent* Mesh, int32 Slot, UMovieSceneComponentMaterialTrack*, FFrameTime)
	{
		if (!OriginalGoalMaterials.ContainsByPredicate([Mesh, Slot](const FMetropiaGoalMaterialState& State)
			{ return State.Mesh == Mesh && State.Slot == Slot; }))
		{
			FMetropiaGoalMaterialState& State = OriginalGoalMaterials.AddDefaulted_GetRef();
			State.Mesh = Mesh;
			State.Slot = Slot;
			State.Material = Mesh->GetMaterial(Slot);
		}
	});
}

void AMetropiaCookingCustomerSpawner::ApplyAdditionalGoalAppearance()
{
	CacheAdditionalGoalMaterials();
	VisitGoalMaterials(AdditionalGoalSequenceActor, [](UMeshComponent* Mesh, int32 Slot, UMovieSceneComponentMaterialTrack* Track, FFrameTime EndTime)
	{
		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot));
		if (!Material)
		{
			Material = Mesh->CreateDynamicMaterialInstance(Slot);
		}
		if (!Material)
		{
			return;
		}
		for (UMovieSceneSection* BaseSection : Track->GetAllSections())
		{
			const UMovieSceneComponentMaterialParameterSection* Section = Cast<UMovieSceneComponentMaterialParameterSection>(BaseSection);
			if (!Section || !Section->IsActive() || (Section->HasStartFrame() && EndTime.FrameNumber < Section->GetInclusiveStartFrame()))
			{
				continue;
			}
			const FFrameTime Time = Section->HasEndFrame() ? FFrameTime(FMath::Min(EndTime.FrameNumber, Section->GetExclusiveEndFrame() - 1)) : EndTime;
			for (const FScalarMaterialParameterInfoAndCurve& Parameter : Section->ScalarParameterInfosAndCurves)
			{
				float Value = 0.f;
				if (Parameter.ParameterCurve.Evaluate(Time, Value))
				{
					Material->SetScalarParameterValueByInfo(Parameter.ParameterInfo, Value);
				}
			}
			for (const FColorMaterialParameterInfoAndCurves& Parameter : Section->ColorParameterInfosAndCurves)
			{
				FLinearColor Value = Material->K2_GetVectorParameterValueByInfo(Parameter.ParameterInfo);
				Parameter.RedCurve.Evaluate(Time, Value.R);
				Parameter.GreenCurve.Evaluate(Time, Value.G);
				Parameter.BlueCurve.Evaluate(Time, Value.B);
				Parameter.AlphaCurve.Evaluate(Time, Value.A);
				Material->SetVectorParameterValueByInfo(Parameter.ParameterInfo, Value);
			}
		}
	});
}

void AMetropiaCookingCustomerSpawner::RestoreGoalProgress()
{
	UGameInstance* Instance = GetGameInstance();
	UMetropiaGameProgressSubsystem* Progress = Instance ? Instance->GetSubsystem<UMetropiaGameProgressSubsystem>() : nullptr;
	bGameClearPending = IsValid(Progress) && Progress->IsGameCompleted();
	bAdditionalGoalPending = IsValid(Progress) && Progress->IsAdditionalGoalPending();
	UpdateGoalBlocking();
	CacheAdditionalGoalMaterials();
	if (IsValid(Progress) && Progress->IsAdditionalGoalProcessed())
	{
		ApplyAdditionalGoalAppearance();
	}
	ApplyGuideContent();
}

void AMetropiaCookingCustomerSpawner::HandleProgressReset()
{
	StopExitSequence();
	bGameClearPending = false;
	bAdditionalGoalPending = false;
	bCookingEndedThisVisit = false;
	UpdateGoalBlocking();
	UpdateRevisitExitBlocking();
	for (const FMetropiaGoalMaterialState& State : OriginalGoalMaterials)
	{
		if (IsValid(State.Mesh))
		{
			State.Mesh->SetMaterial(State.Slot, State.Material);
		}
	}
	OriginalGoalMaterials.Reset();
	ApplyGuideContent();
}

void AMetropiaCookingCustomerSpawner::MarkAdditionalGoalProcessed()
{
	bAdditionalGoalPending = false;
	ApplyAdditionalGoalAppearance();
	ApplyGuideContent();
	if (UGameInstance* Instance = GetGameInstance())
	{
		if (UMetropiaGameProgressSubsystem* Progress = Instance->GetSubsystem<UMetropiaGameProgressSubsystem>())
		{
			// 벽 교체 비용은 게임당 한 번만 낸다. 처리 완료 기록이 있으면 중복 호출이므로 차감하지 않는다.
			if (!Progress->IsAdditionalGoalProcessed())
			{
				ChargeAdditionalGoalCost();
			}
			Progress->MarkAdditionalGoalProcessed();
		}
	}
	// 비용 차감이 끝난 뒤 퀘스트 플로우가 완료 확인과 소지금 분기를 하도록 알린다.
	UMetropiaQuestFunctionLibrary::NotifyQuestFlowEvent(this, EMetropiaQuestFlowEvent::AdditionalGoalApplied);
}

void AMetropiaCookingCustomerSpawner::ChargeAdditionalGoalCost()
{
	UWorld* World = GetWorld();
	AMeropiaCookingGameMode* GameMode = World ? World->GetAuthGameMode<AMeropiaCookingGameMode>() : nullptr;
	if (!IsValid(GameMode))
	{
		return;
	}

	// 연출을 기다리는 동안 소지금을 써서 부족해졌어도 이미 달성한 목표이므로 0원까지만 차감한다.
	// SetMoney로 바꿔야 OnMoneyChanged가 방송되어 소지금 UI가 갱신된다.
	GameMode->SetMoney(FMath::Max(0, GameMode->GetMoney() - GameMode->GetAdditionalTargetMoney()));
}

void AMetropiaCookingCustomerSpawner::PlayNextExitSequence()
{
	// 미지정된 연출은 건너뛰고, 모든 연출이 끝난 뒤에만 완료 후처리를 실행한다.
	while (!PendingExitSequenceSteps.IsEmpty())
	{
		const EExitSequenceStep Step = PendingExitSequenceSteps[0];
		PendingExitSequenceSteps.RemoveAt(0);
		ALevelSequenceActor* Actor = Step == EExitSequenceStep::AdditionalGoal ? AdditionalGoalSequenceActor.Get()
			: Step == EExitSequenceStep::RoundEnd ? RoundEndSequenceActor.Get() : GameSuccessSequenceActor.Get();
		bAdditionalGoalSequencePlaying = Step == EExitSequenceStep::AdditionalGoal;
		if (bAdditionalGoalSequencePlaying)
		{
			CacheAdditionalGoalMaterials();
			if (IsValid(Actor) && IsValid(Actor->GetSequence()))
			{
				// 카메라와 이동 트랙은 기존 종료 설정을 유지하고 머터리얼 트랙만 유지한다.
				const UMovieScene* Scene = Actor->GetSequence()->GetMovieScene();
				for (const FMovieSceneBinding& Binding : Scene->GetBindings())
				{
					for (UMovieSceneTrack* Track : Binding.GetTracks())
					{
						if (Cast<UMovieSceneComponentMaterialTrack>(Track))
						{
							for (UMovieSceneSection* Section : Track->GetAllSections())
							{
								Section->SetCompletionMode(EMovieSceneCompletionMode::KeepState);
							}
						}
					}
				}
			}
		}
		if (PlayExitSequence(Actor))
		{
			return;
		}
		if (bAdditionalGoalSequencePlaying)
		{
			MarkAdditionalGoalProcessed();
		}
		else if (Step == EExitSequenceStep::GameSuccess)
		{
			ShowGameCompletedWidget();
		}
		bAdditionalGoalSequencePlaying = false;
	}
	FinishBusinessExit();
}

void AMetropiaCookingCustomerSpawner::FinishBusinessExit()
{
	if (!bGameClearPending)
	{
		UpdateGoalBlocking();
		return;
	}

	// 완료 연출이 끝났으므로 보류해 둔 소지금과 진행 정보를 초기화한다. 게임 완료 위젯은 시퀀스 이벤트가 표시한다.
	bGameClearPending = false;
	UpdateGoalBlocking();
	ApplyGuideContent();
	if (UWorld* World = GetWorld())
	{
		if (AMeropiaCookingGameMode* GameMode = World->GetAuthGameMode<AMeropiaCookingGameMode>())
		{
			GameMode->FinishGameCompletion();
		}
	}
}

void AMetropiaCookingCustomerSpawner::StopExitSequence()
{
	PendingExitSequenceSteps.Reset();
	bAdditionalGoalSequencePlaying = false;
	ULevelSequencePlayer* Player = ActiveExitSequencePlayer;
	ActiveExitSequencePlayer = nullptr;
	bExitSequencePlaying = false;
	if (IsValid(Player))
	{
		// 델리게이트를 먼저 해제해 정지 알림이 마무리 처리를 다시 실행하지 않게 한다.
		Player->OnFinished.RemoveDynamic(this, &ThisClass::HandleExitSequenceFinished);
		Player->OnStop.RemoveDynamic(this, &ThisClass::HandleExitSequenceFinished);
		Player->Stop();
	}
}

void AMetropiaCookingCustomerSpawner::HandleOnSpawnEnd()
{
	UE_LOG(LogMetropiaQuest, Log, TEXT("[RoundEnd] actor=%s result=%s roundActive=%d world=%s"),
		*GetName(), bRoundActive ? TEXT("RECEIVED") : TEXT("SKIP"), bRoundActive, *GetNameSafe(GetWorld()));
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
	GetWorldTimerManager().ClearTimer(SpawnStopTimer);
	SetRoundBlockingEnabled(false);
	SetActiveGuideWidget(false);

	// 남은 손님을 제거할 때 스폰이 다시 예약되지 않도록 먼저 라운드를 종료한다.
	bRoundActive = false;
	bCookingEndedThisVisit = true;
	UpdateRevisitExitBlocking();
	NotifyLaneMove(false);
	DespawnAll();
	ClearTable();
	LastWaitLineIndex = 0;

	// 결과창의 종료 버튼을 기다리지 않고 이번 영업의 총 소유금으로 퀘스트를 판정한다.
	if (AMeropiaCookingGameMode* GameMode = GetWorld()->GetAuthGameMode<AMeropiaCookingGameMode>())
	{
		GameMode->NotifyBusinessFinished();
	}
	ShowResultWidget();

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
 * @details 재고를 사용하는 주문 중 만들 수 있는 주문만 후보로 삼는다. 후보가 하나도 없으면 필요 재고가 없는 주문(충무김밥)을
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
		if (Order.ItemActor && Order.PickRate > 0.f && HasStockRequirement(Order)
			&& CanFulfillOrder(Order, OutstandingDemand, StockSubsystem))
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
			if (!Order.ItemActor || Order.PickRate <= 0.f || !HasStockRequirement(Order)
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

	// 배정 가능한 재고 사용 주문이 없을 때만 무재고 주문(충무김밥)으로 폴백한다.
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
	
	if (!bSpawnTimeElapsed && IsSpawnPossible()) // 스폰 허용 시간 안에 빈자리가 생기면 스폰을 재개한다.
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

void AMetropiaCookingCustomerSpawner::ApplyGuideContent()
{
	// 데디케이트 서버에는 위젯이 없다. 위젯 클래스가 이 위젯 계열이 아니면 키·문장을 받을 곳이 없다.
	if (IsNetMode(NM_DedicatedServer) || !IsValid(GuideWidgetComponent)
		|| !GuideWidgetComponent->GetWidgetClass()
		|| !GuideWidgetComponent->GetWidgetClass()->IsChildOf(UMetropiaInteractionActionWidget::StaticClass()))
	{
		return;
	}

	// UWidgetComponent가 아직 유저 위젯을 만들지 않았을 수 있으므로 한 번 더 시도한다.
	UMetropiaInteractionActionWidget* ActionWidget = Cast<UMetropiaInteractionActionWidget>(GuideWidgetComponent->GetUserWidgetObject());
	if (!ActionWidget)
	{
		GuideWidgetComponent->InitWidget();
		ActionWidget = Cast<UMetropiaInteractionActionWidget>(GuideWidgetComponent->GetUserWidgetObject());
	}

	if (ActionWidget)
	{
		ActionWidget->SetInteractionAction(GuideInputAction, GetActiveGuideText());
	}
}

const FText& AMetropiaCookingCustomerSpawner::GetActiveGuideText() const
{
	return bAdditionalGoalPending ? AdditionalGoalGuideText : bGameClearPending ? GameClearGuideText : GuideText;
}

void AMetropiaCookingCustomerSpawner::SetActiveGuideWidget(bool bActive)
{
	if (GuideWidgetComponent)
	{
		UMetropiaInteractionActionWidget::SetComponentVisibility(GuideWidgetComponent, bActive);
	}
}
