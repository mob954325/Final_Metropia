#include "MetropiaTrainArea.h"

#include "MetropiaEnemySpawnerActor.h"
#include "MetropiaTrainTrailActor.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Audio/MetropiaSoundTypes.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

namespace
{
	const FName TrainMeshATag(TEXT("TrainMeshA"));
	const FName TrainMeshBTag(TEXT("TrainMeshB"));
	const FName TrainShowOnTriggerTag(TEXT("TrainShowOnTrigger"));
	constexpr float DefaultLightMoveSpeed = 200.0f;
}

AMetropiaTrainArea::AMetropiaTrainArea()
{
	PrimaryActorTick.bCanEverTick = true;

	lightMoveStartSpeed.GetRichCurve()->AddKey(0.0f, DefaultLightMoveSpeed);
	lightMoveEndSpeed.GetRichCurve()->AddKey(0.0f, DefaultLightMoveSpeed);

	lightSplineA = CreateDefaultSubobject<USplineComponent>(TEXT("LightSplineA"));
	lightSplineA->SetupAttachment(RootComponent);

	lightSplineB = CreateDefaultSubobject<USplineComponent>(TEXT("LightSplineB"));
	lightSplineB->SetupAttachment(RootComponent);

	moveSpline = CreateDefaultSubobject<USplineComponent>(TEXT("MoveSpline"));
	moveSpline->SetupAttachment(RootComponent);
	
	moveSplineTriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("MoveSplineTriggerBox"));
	moveSplineTriggerBox->SetupAttachment(RootComponent);
	moveSplineTriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	moveSplineTriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	moveSplineTriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	moveSplineTriggerBox->SetGenerateOverlapEvents(true);
	
	MoveTimelineComponent = CreateDefaultSubobject<UTimelineComponent>(TEXT("MoveTimelineComponent"));
	
	AnchorMovePointComponent = CreateDefaultSubobject<UArrowComponent>(TEXT("AnchorMovePointComponent"));
	AnchorMovePointComponent->SetupAttachment(RootComponent);
}

void AMetropiaTrainArea::BeginPlay()
{
	Super::BeginPlay();

		moveSplineTriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnMoveSplineTriggerBeginOverlap);

	TArray<AActor*> OverlappingCharacters;
	moveSplineTriggerBox->GetOverlappingActors(OverlappingCharacters, ACharacter::StaticClass());
	for (AActor* Character : OverlappingCharacters)
	{
		OnMoveSplineTriggerBeginOverlap(moveSplineTriggerBox, Character, nullptr, 0, false, FHitResult());
	}

	UpdateShowOnTriggerMeshVisibility(false);

	bWasOverlappingCharacter = HasOverlappingCharacter();
	UpdateMeshVisibility(bWasOverlappingCharacter);

	MoveLightAlongSpline(lightActorA, lightSplineA, lightMoveStartSpeed, lightMoveElapsedTime, currentLightDistanceA, 0.0f);
	MoveLightAlongSpline(lightActorB, lightSplineB, lightMoveEndSpeed, lightMoveElapsedTime, currentLightDistanceB, 0.0f);
	
	if (moveSpline->GetNumberOfSplinePoints() < 4)
	{
		UE_LOG(LogTemp, Error, TEXT("TrainArea : MoveSpline point number is not 4.")); // 스플라인 위치는 반드시 4개를 지정한다.
	}
	
	// Curve 연결
	if (MoveCurve)
	{
		FOnTimelineFloat UpdateDelegate;
		UpdateDelegate.BindUFunction(this, FName("OnMoveTimelineUpdate"));
		MoveTimelineComponent->AddInterpFloat(MoveCurve, UpdateDelegate);
	}
	
	MoveToStartPoint();
	
	// 스포너 이벤트 추가
	if(EnemySpawner)
	{
		EnemySpawner->OnAllSpawnedEnemyDead.AddUniqueDynamic(this, &AMetropiaTrainArea::OnWaitMoveToPointTimerEnd);
	}
	
	// 타임라인 끝날 때 이벤트 등록
	if (MoveTimelineComponent)
	{
		FOnTimelineEvent FinishedEvent;
		FinishedEvent.BindUFunction(this, FName("OnMoveTimelineFinished"));

		MoveTimelineComponent->SetTimelineFinishedFunc(FinishedEvent);
	}
}

void AMetropiaTrainArea::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopTrainRideCameraShake();
	Super::EndPlay(EndPlayReason);
}

void AMetropiaTrainArea::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateEffectOnMove(DeltaTime);
}

void AMetropiaTrainArea::MoveToStartPoint()
{
	if (!TargetTrail) return;
	
	MoveTo(TargetTrail->GetSplinePointLocationByIndex(0));	
	TrainPositionState = ETrainPositionState::None;
	bIsCallEndEvent = false;
}

void AMetropiaTrainArea::MoveToButtonPoint()
{	
	if (!TargetTrail) return;
	
	MoveTo(TargetTrail->GetSplinePointLocationByIndex(1));
	TrainPositionState = ETrainPositionState::Start;
	bIsCallEndEvent = false;
}

void AMetropiaTrainArea::MoveToEnemySpawnPoint()
{
	if (!TargetTrail) return;
	
	PlayEntryDoorOpen(true); // 문 닫기
	PlayTrainSound(TrainDepartureSoundID);
	PlayCameraShake(TrainDepartureCameraShakeClass);
	MoveTo(TargetTrail->GetSplinePointLocationByIndex(2));
	TrainPositionState = ETrainPositionState::EnemySpawn;
	bIsCallEndEvent = false;
	bIsMoveToEnemySpawnArea = true;
	ResetLightElapsedValue();
}

void AMetropiaTrainArea::MoveToEndPoint()
{
	if (!TargetTrail) return;
	
	MoveTo(TargetTrail->GetSplinePointLocationByIndex(3));
	TrainPositionState = ETrainPositionState::End;
	bIsCallEndEvent = false;
	ResetLightElapsedValue();
}

void AMetropiaTrainArea::PlaySound()
{
	switch (SoundType)
	{
		case EMetropiaSoundCategory::AMB:
			UMetropiaSoundFunctionLibrary::PlayAMB(this, SoundID);
			break;
		default:
			break;	
	}
}

void AMetropiaTrainArea::StopSound()
{
	switch (SoundType)
	{
		case EMetropiaSoundCategory::AMB:
			UMetropiaSoundFunctionLibrary::StopAMB(this);
			break;
		default:
			break;	
	}
}

void AMetropiaTrainArea::PlayTrainSound(FName SoundId)
{
	if (!SoundId.IsNone())
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, SoundId, GetActorLocation());
	}
}

void AMetropiaTrainArea::PlayCameraShake(TSubclassOf<UCameraShakeBase> CameraShakeClass)
{
	if (!CameraShakeClass)
	{
		return;
	}

	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	if (CameraManager)
	{
		CameraManager->StartCameraShake(CameraShakeClass);
	}
}

void AMetropiaTrainArea::StartTrainRideCameraShake()
{
	if (ActiveTrainRideCameraShake.IsValid() || !TrainRideLoopCameraShakeClass)
	{
		return;
	}

	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	if (CameraManager)
	{
		ActiveTrainRideCameraShake = CameraManager->StartCameraShake(TrainRideLoopCameraShakeClass);
	}
}

void AMetropiaTrainArea::StopTrainRideCameraShake()
{
	UCameraShakeBase* ActiveShake = ActiveTrainRideCameraShake.Get();
	if (!IsValid(ActiveShake))
	{
		ActiveTrainRideCameraShake.Reset();
		return;
	}

	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	if (CameraManager)
	{
		CameraManager->StopCameraShake(ActiveShake, true);
	}
	ActiveTrainRideCameraShake.Reset();
}

FName AMetropiaTrainArea::GetMeshTagToHide() const
{
	switch (meshToHide)
	{
	case ETrainAreaMeshToHide::MeshA:
		return TrainMeshATag;
	case ETrainAreaMeshToHide::MeshB:
		return TrainMeshBTag;
	default:
		return NAME_None;
	}
}

void AMetropiaTrainArea::UpdateMeshVisibility(bool bShouldHide)
{
	const FName MeshTagToHide = GetMeshTagToHide();
	if (MeshTagToHide.IsNone())
	{
		return;
	}

	TArray<UStaticMeshComponent*> StaticMeshComponents;
	GetComponents<UStaticMeshComponent>(StaticMeshComponents, true);

	for (UStaticMeshComponent* Mesh : StaticMeshComponents)
	{
		if (IsValid(Mesh) && Mesh->ComponentHasTag(MeshTagToHide))
		{
			Mesh->SetHiddenInGame(bShouldHide, true);
		}
	}
	
	
}

void AMetropiaTrainArea::UpdateShowOnTriggerMeshVisibility(bool bShouldShow)
{
	TArray<UStaticMeshComponent*> StaticMeshComponents;
	GetComponents<UStaticMeshComponent>(StaticMeshComponents, true);

	for (UStaticMeshComponent* Mesh : StaticMeshComponents)
	{
		if (IsValid(Mesh) && Mesh->ComponentHasTag(TrainShowOnTriggerTag))
		{
			Mesh->SetHiddenInGame(!bShouldShow, true);
		}
	}
}

void AMetropiaTrainArea::MoveLightAlongSpline(
	AActor* LightActor,
	USplineComponent* LightSpline,
	const FRuntimeFloatCurve& MoveSpeedCurve,
	float ElapsedTime,
	float& CurrentDistance,
	float DeltaTime)
{
	if (!IsValid(LightActor) || !IsValid(LightSpline))
	{
		return;
	}

	const float SplineLength = LightSpline->GetSplineLength();
	if (SplineLength <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float MoveSpeed = MoveSpeedCurve.GetRichCurveConst()->Eval(ElapsedTime);
	CurrentDistance = FMath::Fmod(CurrentDistance + FMath::Max(0.0f, MoveSpeed) * DeltaTime, SplineLength);	

	const FTransform LightTransform = LightSpline->GetTransformAtDistanceAlongSpline(
		CurrentDistance,
		ESplineCoordinateSpace::World);

	LightActor->SetActorLocationAndRotation(
		LightTransform.GetLocation(),
		LightTransform.GetRotation(),
		false,
		nullptr,
		ETeleportType::TeleportPhysics);
}

void AMetropiaTrainArea::OnMoveSplineTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (bIsMoveToEnemySpawnArea)
	{
		return;
	}
	
	// 스폰 무시할 건지 확인하기
	if (bIsIgnoreSpawnerArea)
	{
		MoveToEnemySpawnPoint(); 
		bIsMovingAlongSpline = true;
		
		// 엔드포인트로 이동하는 타이머 생성하기.
		GetWorld()->GetTimerManager().SetTimer(
			WaitMoveToEndPointTimer, 
			this, &ThisClass::OnWaitMoveToPointTimerEnd, 
			MoveToEndPointDelay, false);
	}
	else
	{
		MoveToEnemySpawnPoint();		
		bIsMovingAlongSpline = true;		
	}

	StartTrainRideCameraShake();
}

void AMetropiaTrainArea::OnMoveTimelineUpdate(float Alpha)
{
	const FVector NewLocation = FMath::Lerp(MoveStartLocation, MoveTargetLocation, Alpha);
	SetActorLocation(NewLocation);
	
	if (!bIsCallEndEvent && Alpha >= 1.0f)
	{
		// 도착 할 때 호출할 내용		
		if (TrainPositionState == ETrainPositionState::Start)
		{
			bIsCallEndEvent = true;
		}
		else if (TrainPositionState == ETrainPositionState::EnemySpawn)
		{
			bIsCallEndEvent = true;
			if (EnemySpawner)
			{
				PlayTrainSound(CeilingCollapseSoundID);
				PlayCameraShake(CeilingCollapseCameraShakeClass);
				EnemySpawner->SpawnEnemy();
			}
		}
		else if (TrainPositionState == ETrainPositionState::End)
		{
			bIsCallEndEvent = true;			
		}
	}
}

void AMetropiaTrainArea::MoveTo(const FVector& TargetLocation)
{
	MoveStartLocation = GetActorLocation();
	MoveTargetLocation = TargetLocation;
	
	if (AnchorMovePointComponent)
	{
		// Actor 중심에서 Anchor까지의 월드 오프셋
		const FVector AnchorOffset =
			AnchorMovePointComponent->GetComponentLocation() - GetActorLocation();

		// Anchor가 TargetLocation에 오도록 Actor의 목표 위치 보정
		MoveTargetLocation = TargetLocation - AnchorOffset;	
	}

	MoveTimelineComponent->PlayFromStart();
}

/**
 * @brief 연출용 빛 누적 거리 초기화
 * @author 이성호
 */
void AMetropiaTrainArea::ResetLightElapsedValue()
{
	currentLightDistanceA = 0.f;
	currentLightDistanceB = 0.f;
	lightMoveElapsedTime = 0.f;
}

void AMetropiaTrainArea::OnWaitMoveToPointTimerEnd()
{
	StopTrainRideCameraShake();
	MoveToEndPoint();
	bIsMovingAlongSpline = false;			
}

/**
 * @brief 이동 업데이트 중에 실행할 연출 내용
 * @author 이성호
 * @details  1. 트리거에 진입하면 이동한다. -> 실행 준비
			 2. 트리거에 진입하면 사운드와 빛 이동이 시작한다.
 */
void AMetropiaTrainArea::UpdateEffectOnMove(float DeltaTime)
{
	if (!bIsMoveToEnemySpawnArea)
	{
		return; // note 적 스폰 지점 이동할 때 부터 실행하도록 한다.
	}
	
	// 1. 이동 확인
	if (bIsMovingAlongSpline)
	{
		MoveLightAlongSpline(lightActorA, lightSplineA, lightMoveStartSpeed, lightMoveElapsedTime, currentLightDistanceA, DeltaTime);
		MoveLightAlongSpline(lightActorB, lightSplineB, lightMoveStartSpeed, lightMoveElapsedTime, currentLightDistanceB, DeltaTime);

	}
	else
	{
		// 빛 이동
		MoveLightAlongSpline(lightActorA, lightSplineA, lightMoveEndSpeed, lightMoveElapsedTime, currentLightDistanceA, DeltaTime);
		MoveLightAlongSpline(lightActorB, lightSplineB, lightMoveEndSpeed, lightMoveElapsedTime, currentLightDistanceB, DeltaTime);
		StopSound();
	}
	
	// 2. 연출 업데이트
	if (!bIsPlaySound)
	{
		PlaySound();
		bIsPlaySound = true;
	}
	

	lightMoveElapsedTime += DeltaTime;
}

void AMetropiaTrainArea::OnMoveTimelineFinished()
{
	switch (TrainPositionState)
	{
	case ETrainPositionState::Start:
		{
			PlayEntryDoorOpen(false);
			PlayCameraShake(TrainEnterCameraShakeClass);	
		}		
		break;
	case ETrainPositionState::End:
		{
			PlayExitDoorOpen(false);
		}
		break;
	case ETrainPositionState::EnemySpawn:
		{
			
		}
		break;
	}
}
