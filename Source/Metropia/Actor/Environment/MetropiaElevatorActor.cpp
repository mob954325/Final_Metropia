/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
* [261023] 결과 위젯 없이도 트리거 시퀀스 발동, bUseResultWidget으로 결과 위젯 표시 여부 결정
* [261023] 위젯 클래스가 비어 있는 정상 설정에서 경고 로그 제거, 위젯 표시 경로에서만 플레이어 보관
*/
// @date 2026-10-23

#include "MetropiaElevatorActor.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"

#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/UI/Battle/Result/BattleResultActivatableWidget.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"


AMetropiaElevatorActor::AMetropiaElevatorActor()
{
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

	PrimaryActorTick.bCanEverTick = false;
	
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>("SceneComponent");
	RootComponent = RootSceneComponent;
	
	TriggerSphereComponent = CreateDefaultSubobject<USphereComponent>("TriggerSphereComponent");
	TriggerSphereComponent->SetupAttachment(RootComponent);
	TriggerSphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TriggerSphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerSphereComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerSphereComponent->SetGenerateOverlapEvents(false);
}

void AMetropiaElevatorActor::BeginPlay()
{
	// 블루프린트의 컴포넌트 기본값과 관계없이 잠긴 상태로 시작한다.
	DisableExitTrigger();
	Super::BeginPlay();
	TriggerSphereComponent->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::HandleTriggerBeginOverlap);
}

void AMetropiaElevatorActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ResultDisplayTimerHandle);
	TriggerSphereComponent->OnComponentBeginOverlap.RemoveDynamic(this, &ThisClass::HandleTriggerBeginOverlap);
	Super::EndPlay(EndPlayReason);
}

void AMetropiaElevatorActor::EnableExitTrigger()
{
	if (bExitTriggerEnabled || !IsValid(TriggerSphereComponent) || IsActorBeingDestroyed())
	{
		return;
	}

	// 충돌 설정 중 발생하는 오버랩에서도 활성 상태를 확인할 수 있게 먼저 기록한다.
	bExitTriggerEnabled = true;
	TriggerSphereComponent->SetGenerateOverlapEvents(true);
	TriggerSphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	if (IsActorBeingDestroyed() || !bExitTriggerEnabled)
	{
		return;
	}

	// 활성화 전에 내부에 들어와 있던 플레이어도 기존 정산 경로로 처리한다.
	TriggerSphereComponent->UpdateOverlaps();
	TArray<AActor*> OverlappingActors;
	TriggerSphereComponent->GetOverlappingActors(OverlappingActors, APawn::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (IsActorBeingDestroyed() || !bExitTriggerEnabled || bResultDisplayRequested)
		{
			break;
		}
		HandleTriggerBeginOverlap(TriggerSphereComponent, Actor, nullptr, INDEX_NONE, false, FHitResult());
	}
}

void AMetropiaElevatorActor::DisableExitTrigger()
{
	bExitTriggerEnabled = false;
	if (IsValid(TriggerSphereComponent))
	{
		TriggerSphereComponent->SetGenerateOverlapEvents(false);
		TriggerSphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AMetropiaElevatorActor::HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!bExitTriggerEnabled || bResultDisplayRequested || !IsValid(Pawn) || !Pawn->IsPlayerControlled())
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(Pawn->GetController());
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return;
	}

	// 위젯 클래스가 비어 있거나 bUseResultWidget이 꺼져 있으면 시퀀스만 재생하고 결과 위젯은 생략한다.
	const bool bShowResult = ShouldShowResultWidget() && ResultWidgetClass != nullptr;

	// 시퀀스 재생 중 발생하는 추가 오버랩도 무시한다.
	bResultDisplayRequested = true;
	PlayElevatorSequence();

	if (IsActorBeingDestroyed() || !bShowResult)
	{
		return;
	}

	ResultPlayerController = PlayerController;

	// 트리거에서 나가더라도 최초 진입에 예약한 결과창을 표시한다.
	if (ResultDisplayDelay <= 0.f)
	{
		ShowResultWidget();
	}
	else
	{
		GetWorldTimerManager().SetTimer(ResultDisplayTimerHandle, this,
			&ThisClass::ShowResultWidget, ResultDisplayDelay, false);
	}
}

bool AMetropiaElevatorActor::ShouldShowResultWidget() const
{
	return bUseResultWidget;
}

void AMetropiaElevatorActor::ShowResultWidget()
{
	// 예약 후 플래그가 꺼진 경우에도 표시하지 않는다.
	if (!ShouldShowResultWidget())
	{
		ResultPlayerController.Reset();
		return;
	}

	APlayerController* PlayerController = ResultPlayerController.Get();
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController() || !ResultWidgetClass)
	{
		bResultDisplayRequested = false;
		ResultPlayerController.Reset();
		UE_LOG(LogTemp, Warning, TEXT("엘리베이터 결과창 표시에 필요한 플레이어 또는 위젯 클래스가 유효하지 않습니다: %s"), *GetName());
		return;
	}

	ResultWidget = CreateWidget<UBattleResultActivatableWidget>(PlayerController, ResultWidgetClass);
	if (!IsValid(ResultWidget))
	{
		bResultDisplayRequested = false;
		ResultPlayerController.Reset();
		UE_LOG(LogTemp, Warning, TEXT("엘리베이터 결과 위젯 생성에 실패했습니다: %s"), *GetName());
		return;
	}

	ResultWidget->AddToViewport();
}

bool AMetropiaElevatorActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	OnInteractToElevator.Broadcast();
	return true;
}

void AMetropiaElevatorActor::ChangeToTargetLevel()
{
	if (LevelToOpen.IsNull())
	{
		return;	
	}
	
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, LevelToOpen, true);
}
