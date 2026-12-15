/*
* [261105] 승강장·하차역으로 출발할 때 열차 유리와 창문 판을 모두 끔 (KAN-1134)
* @date 2026-11-05
* [261109] 문 차단을 Exit 역할 트리거 대신 전용 박스(Back/FrontDoorBlockVolume)로 분리 (구르기 승차 무시 대응)
*/
#include "MetropiaTrainArea.h"

#include "MeropiaScreenDoorActor.h"
#include "MetropiaEnemySpawnerActor.h"
#include "MetropiaTrainWindowBreakComponent.h"
#include "MetropiaTrainWindowEntryComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/TriggerBox.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/LightComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Audio/MetropiaSoundTypes.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Vision/MetropiaVisionVignetteComponent.h"

namespace
{
	const FName TrainMeshATag(TEXT("TrainMeshA"));
	const FName TrainMeshBTag(TEXT("TrainMeshB"));
	const FName TrainShowOnTriggerTag(TEXT("TrainShowOnTrigger"));
	constexpr float DefaultLightMoveSpeed = 200.0f;

	// 플레이어 Pawn만 감지하는 트리거 박스 설정
	void SetupPlayerTriggerBox(UBoxComponent* TriggerBox, USceneComponent* Parent)
	{
		TriggerBox->SetupAttachment(Parent);
		TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
		TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		TriggerBox->SetGenerateOverlapEvents(true);
	}

	// 문 차단 전용 박스 설정. 평소에는 아무것도 막지 않고 감지도 하지 않는다.
	void SetupDoorBlockBox(UBoxComponent* BlockBox, USceneComponent* Parent)
	{
		BlockBox->SetupAttachment(Parent);
		BlockBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BlockBox->SetCollisionResponseToAllChannels(ECR_Ignore);
		BlockBox->SetGenerateOverlapEvents(false);
		BlockBox->SetCanEverAffectNavigation(false);
	}

	// 문 차단 박스의 Pawn 응답을 Block(플레이어를 막음) / Ignore(통과)로 전환한다.
	void SetDoorBlockBoxBlockPawn(UBoxComponent* BlockBox, bool bBlock)
	{
		if (IsValid(BlockBox))
		{
			BlockBox->SetCollisionResponseToChannel(ECC_Pawn, bBlock ? ECR_Block : ECR_Ignore);
		}
	}

	bool IsPlayerActor(const AActor* Actor)
	{
		const APawn* Pawn = Cast<APawn>(Actor);
		return IsValid(Pawn) && Pawn->IsPlayerControlled();
	}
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

	TrainWindowBreakComponent = CreateDefaultSubobject<UMetropiaTrainWindowBreakComponent>(TEXT("TrainWindowBreakComponent"));
	TrainWindowEntryComponent = CreateDefaultSubobject<UMetropiaTrainWindowEntryComponent>(TEXT("TrainWindowEntryComponent"));

	// Entry 볼륨은 부모의 Back/FrontCharacterTriggerVolume을 사용하므로 Exit 볼륨만 생성한다.
	BackExitTriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("BackExitTriggerVolume"));
	SetupPlayerTriggerBox(BackExitTriggerVolume, RootComponent);
	FrontExitTriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("FrontExitTriggerVolume"));
	SetupPlayerTriggerBox(FrontExitTriggerVolume, RootComponent);

	// 문 차단은 트리거가 아닌 전용 박스가 맡는다. (위치·크기는 BP에서 문 통로에 맞춘다)
	BackDoorBlockVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("BackDoorBlockVolume"));
	SetupDoorBlockBox(BackDoorBlockVolume, RootComponent);
	FrontDoorBlockVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("FrontDoorBlockVolume"));
	SetupDoorBlockBox(FrontDoorBlockVolume, RootComponent);

	MoveTimelineComponent = CreateDefaultSubobject<UTimelineComponent>(TEXT("MoveTimelineComponent"));

	AnchorMovePointComponent = CreateDefaultSubobject<UArrowComponent>(TEXT("AnchorMovePointComponent"));
	AnchorMovePointComponent->SetupAttachment(RootComponent);
}

void AMetropiaTrainArea::BeginPlay()
{
	Super::BeginPlay();

	// 열차 출발(MoveToEnemySpawnPoint 이후 연출)은 승차 문 타이머가 만료돼 승차 문이 닫히기 시작한 뒤
	// DepartureDelayAfterBackDoorClose초 뒤에 StartDepartureToEnemySpawn()으로 실행된다.

	// Entry 볼륨 이벤트는 부모 BeginPlay에서 바인딩되며 아래 override 함수로 들어온다.
	BackExitTriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnBackExitTriggerBeginOverlap);
	BackExitTriggerVolume->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnBackExitTriggerEndOverlap);
	FrontExitTriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnFrontExitTriggerBeginOverlap);
	FrontExitTriggerVolume->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnFrontExitTriggerEndOverlap);

	// 하차 스크린도어가 지정된 열차는 스크린도어 접촉으로 하차를 판정하므로, 하차 Entry 역할 볼륨은 충돌을 끈다.
	// (Entry 역할 볼륨은 차단 볼륨이 아니므로 꺼도 문 차단에는 영향이 없다. 컴포넌트는 BP 호환을 위해 남겨 둔다.)
	if (HasAlightingScreenDoors())
	{
		if (UBoxComponent* AlightingEntryVolume = bReverseDirection ? GetBackEntryRoleVolume() : GetFrontEntryRoleVolume())
		{
			AlightingEntryVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}

		for (AMeropiaScreenDoorActor* ScreenDoor : AlightingScreenDoors)
		{
			if (IsValid(ScreenDoor))
			{
				ScreenDoor->OnPlayerTouched.AddUniqueDynamic(this, &ThisClass::OnAlightingScreenDoorTouched);
			}
		}
	}

	InitTriggerOverlapState();

	// 출발 시 적 처치 트리거는 평소에 꺼 둔다. (KillEnemiesInDepartureTrigger 실행 순간에만 켜진다.)
	SetDepartureKillTriggerEnabled(false);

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
		EnemySpawner->OnAllSpawnedEnemyDead.AddUniqueDynamic(this, &AMetropiaTrainArea::OnAllEnemyDead);

		// 스폰된 몬스터를 창문으로 진입시킨다. (Arm 이후에만 동작)
		if (TrainWindowEntryComponent)
		{
			TrainWindowEntryComponent->BindSpawner(EnemySpawner);
		}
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
	StopTrainRideCameraShake(true);
	SetTrainVisionRemoved(false, true);

	for (AMeropiaScreenDoorActor* ScreenDoor : AlightingScreenDoors)
	{
		if (IsValid(ScreenDoor))
		{
			ScreenDoor->OnPlayerTouched.RemoveDynamic(this, &ThisClass::OnAlightingScreenDoorTouched);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BackEntryTimer);
		World->GetTimerManager().ClearTimer(FrontEntryTimer);
		World->GetTimerManager().ClearTimer(EnemyClearMoveTimer);
		World->GetTimerManager().ClearTimer(DepartureTimer);
	}

	Super::EndPlay(EndPlayReason);
}

void AMetropiaTrainArea::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateEffectOnMove(DeltaTime);
	UpdateInsideOccupancy();
}

void AMetropiaTrainArea::MoveToStartPoint()
{
	if (!StartTargetPoint) return;

	MoveTo(StartTargetPoint->GetActorLocation());
	TrainPositionState = ETrainPositionState::None;
	bIsCallEndEvent = false;
}

void AMetropiaTrainArea::MoveToButtonPoint()
{	
	if (!ButtonTargetPoint) return;

	// 승강장으로 출발할 때(아직 멀리 있을 때) 열차 유리를 모두 끈다. 유리가 스크린도어보다 앞에 그려지기 때문이다.
	// 도착 순간에 끄면 창 색이 바뀌는 게 보인다. ( 261106 : KAN-1134 )
	if (TrainWindowBreakComponent)
	{
		TrainWindowBreakComponent->HideAllGlass();
	}

	MoveTo(ButtonTargetPoint->GetActorLocation());
	PlayTrainSound(TrainArrivedSoundID);
	TrainPositionState = ETrainPositionState::Start;
	bIsCallEndEvent = false;
}

void AMetropiaTrainArea::MoveToEnemySpawnPoint()
{
	if (!EnemySpawnTargetPoint) return;

	// PlayEntryDoorOpen(true); // 문 닫기
	PlayTrainSound(TrainDepartureSoundID);
	PlayCameraShake(TrainDepartureCameraShakeClass);
	MoveTo(EnemySpawnTargetPoint->GetActorLocation());
	TrainPositionState = ETrainPositionState::EnemySpawn;
	bIsCallEndEvent = false;
	bIsMoveToEnemySpawnArea = true;
	ResetLightElapsedValue();
	SetLightsEnabled(true); // 이전 End 도착에서 꺼졌던 빛을 다시 켠다.
}

void AMetropiaTrainArea::MoveToEndPoint()
{
	if (!EndTargetPoint) return;

	if (TrainWindowBreakComponent)
	{
		// 파편은 월드 좌표에서 움직이므로, 열차가 출발하기 전에 남은 파편을 모두 지운다.
		TrainWindowBreakComponent->ClearPieces();
		// 하차 승강장에도 스크린도어가 있으므로 남은 창문 판도 출발할 때 함께 끈다. ( 261106 : KAN-1134 )
		TrainWindowBreakComponent->HideAllGlass();
	}

	MoveTo(EndTargetPoint->GetActorLocation());
	PlayTrainSound(TrainArrivedSoundID);
	TrainPositionState = ETrainPositionState::End;
	bIsCallEndEvent = false;
	ResetLightElapsedValue();
}

void AMetropiaTrainArea::PlayAMBSound()
{
	UMetropiaSoundFunctionLibrary::PlayAMB(this, TrainRideAMBSoundID, TrainRideAMBFadeInTime);
}

void AMetropiaTrainArea::StopAMBSound()
{	
	UMetropiaSoundFunctionLibrary::StopAMB(this, TrainRideAMBFadeOutTime);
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

void AMetropiaTrainArea::StopTrainRideCameraShake(bool bImmediately)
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
		CameraManager->StopCameraShake(ActiveShake, bImmediately);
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

void AMetropiaTrainArea::SetLightsEnabled(bool bEnabled)
{
	for (AActor* LightActor : { lightActorA.Get(), lightActorB.Get() })
	{
		if (!IsValid(LightActor))
		{
			continue;
		}

		TInlineComponentArray<ULightComponent*> LightComponents(LightActor);
		for (ULightComponent* LightComponent : LightComponents)
		{
			LightComponent->SetVisibility(bEnabled);
		}
	}
}

/**
 * @brief 적 스폰 지점으로 열차 출발 (기존 OnMoveSplineTriggerBeginOverlap 내용)
 * @details OnBackEntryDelayCompleted 호출 후 DepartureDelayAfterBackDoorClose초 뒤에 실행된다.
 */
void AMetropiaTrainArea::StartDepartureToEnemySpawn()
{
	if (bIsMoveToEnemySpawnArea)
	{
		return;
	}

	// 열차가 출발하는 순간, 트리거 박스에 감지된 적을 모두 사망시킨다.
	KillEnemiesInDepartureTrigger();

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

/**
 * @brief DepartureKillTriggerBox의 충돌(Pawn Overlap)을 켜거나 끈다.
 */
void AMetropiaTrainArea::SetDepartureKillTriggerEnabled(bool bEnabled)
{
	if (!IsValid(DepartureKillTriggerBox))
	{
		return;
	}

	UPrimitiveComponent* TriggerComponent = DepartureKillTriggerBox->GetCollisionComponent();
	if (!IsValid(TriggerComponent))
	{
		return;
	}

	if (!bEnabled)
	{
		TriggerComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}

	TriggerComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerComponent->SetGenerateOverlapEvents(true);
}

/**
 * @brief DepartureKillTriggerBox를 켜서 안에 감지된 모든 적을 사망시킨 뒤 다시 끈다.
 * @details 열차 출발(StartDepartureToEnemySpawn) 시 호출된다. 서버에서만 동작한다.
 *          사망 처리는 DieWithoutDrop(내부적으로 IMetropiaCombatInterface::Die 사용)을 쓰므로
 *          아이템 드랍만 생략되고 래그돌 / 디졸브 / OnDead 브로드캐스트(스포너 집계 포함)는 일반 처치와 동일하게 실행된다.
 * @return 사망 처리한 적의 수
 */
int32 AMetropiaTrainArea::KillEnemiesInDepartureTrigger()
{
	if (!HasAuthority() || !IsValid(DepartureKillTriggerBox))
	{
		return 0;
	}

	UPrimitiveComponent* TriggerComponent = DepartureKillTriggerBox->GetCollisionComponent();
	if (!IsValid(TriggerComponent))
	{
		return 0;
	}

	SetDepartureKillTriggerEnabled(true);
	TriggerComponent->UpdateOverlaps(); // 방금 켠 충돌의 오버랩 정보를 즉시 갱신한다.

	TArray<AActor*> OverlappingEnemies;
	TriggerComponent->GetOverlappingActors(OverlappingEnemies, AMetropiaEnemyCharacterBase::StaticClass());

	int32 KilledCount = 0;
	for (AActor* Actor : OverlappingEnemies)
	{
		AMetropiaEnemyCharacterBase* Enemy = Cast<AMetropiaEnemyCharacterBase>(Actor);
		if (!IsValid(Enemy) || IMetropiaCombatInterface::Execute_IsDead(Enemy))
		{
			continue;
		}

		// 공격자가 없는 사망이므로 SourceActor는 nullptr (넉백 임펄스 없이 쓰러진다.)
		// 처치 보상이 아니므로 아이템 드랍은 하지 않는다.
		Enemy->DieWithoutDrop(nullptr);
		++KilledCount;
	}

	SetDepartureKillTriggerEnabled(false);
	return KilledCount;
}

void AMetropiaTrainArea::OnMoveTimelineUpdate(float Alpha)
{
	const FVector NewLocation = FMath::Lerp(MoveStartLocation, MoveTargetLocation, Alpha);
	MoveWithPassengers(NewLocation);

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
				if (TrainWindowBreakComponent)
				{
					if (TrainWindowEntryComponent && TrainWindowEntryComponent->IsEntryEnabled())
					{
						// 열차 유리를 투명으로 바꾸고 창문 액터의 판을 보이게만 한다. 유리는 몬스터가 부딪힌 순간에 깨진다.
						TrainWindowBreakComponent->PrepareGlass();
						TrainWindowEntryComponent->Arm();
					}
					else
					{
						// 진입 연출을 끄면 몬스터가 쏟아지는 순간 창문을 한꺼번에 깨뜨린다. (스폰 위치에서 가까운 창문부터)
						TrainWindowBreakComponent->BreakWindows(EnemySpawner->GetActorLocation());
					}
				}
				EnemySpawner->SpawnEnemy();
			}
		}
		else if (TrainPositionState == ETrainPositionState::End)
		{
			bIsCallEndEvent = true;
			// EndTargetPoint에 도착하면 연출용 빛(A, B)을 즉시 끈다.
			SetLightsEnabled(false);
		}
	}
}

void AMetropiaTrainArea::MoveWithPassengers(const FVector& NewLocation)
{
	TArray<ACharacter*, TInlineAllocator<4>> Passengers;

	const UWorld* World = GetWorld();
	if (bCarryPassengers && World)
	{
		// 열차를 옮기기 전의 볼륨 위치로 탑승 여부를 판정한다. (옮긴 뒤에 보면 볼륨이 먼저 가 버려 빠른 구간에서 놓친다.)
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* PlayerController = It->Get();
			ACharacter* Character = PlayerController ? Cast<ACharacter>(PlayerController->GetPawn()) : nullptr;
			if (!IsValid(Character))
			{
				continue;
			}

			const UPrimitiveComponent* MovementBase = Character->GetMovementBase();
			const bool bBasedOnThisTrain = IsValid(MovementBase) && MovementBase->GetOwner() == this;
			if (bBasedOnThisTrain || IsLocationInsideTrain(Character->GetActorLocation()))
			{
				Passengers.Add(Character);
			}
		}
	}

	const FVector Delta = NewLocation - GetActorLocation();
	SetActorLocation(NewLocation);

	if (Delta.IsNearlyZero())
	{
		return;
	}

	for (ACharacter* Passenger : Passengers)
	{
		// 스윕 없이 옮겨 의자 등과 겹쳐도 밀려나지 않는다. TeleportPhysics라 이동 컴포넌트가 이 이동을 속도로 환산하지 않는다.
		Passenger->SetActorLocation(Passenger->GetActorLocation() + Delta, false, nullptr, ETeleportType::TeleportPhysics);

		// Base(열차 바닥)가 이미 새 위치이고 캐릭터도 같이 옮겼으므로, 이동 컴포넌트가 Base 이동량을 한 번 더 적용하지 않게 기준을 갱신한다.
		if (UCharacterMovementComponent* Movement = Passenger->GetCharacterMovement())
		{
			Movement->SaveBaseLocation();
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

/**
 * @brief 스폰된 적이 모두 처치되면 MoveToEndPointAfterClearDelay 뒤에 EndPoint로 이동한다.
 */
void AMetropiaTrainArea::OnAllEnemyDead()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	if (TimerManager.IsTimerActive(EnemyClearMoveTimer))
	{
		return; // 이미 이동 대기 중
	}

	if (MoveToEndPointAfterClearDelay <= 0.f)
	{
		OnWaitMoveToPointTimerEnd();
		return;
	}

	TimerManager.SetTimer(EnemyClearMoveTimer, this, &ThisClass::OnWaitMoveToPointTimerEnd, MoveToEndPointAfterClearDelay, false);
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
	}
	
	// 환경음 사운드 업데이트
	if (bIsMovingAlongSpline)
	{
		if (!bIsPlaySound)
		{
			PlayAMBSound();
			bIsPlaySound = true;
		}
	}
	else if (bIsPlaySound)
	{
		StopAMBSound();
		bIsPlaySound = false;
	}

	lightMoveElapsedTime += DeltaTime;
}

/**
 * @brief 승차 / 하차 조건을 다시 평가해 두 문의 타이머를 갱신한다.
 */
void AMetropiaTrainArea::RefreshDoorTimers()
{
	UpdateAlightingPassedLatch();
	UpdateBackEntryTimer();
	UpdateFrontEntryTimer();
}

/**
 * @brief 승차 조건 : 출발 전 승차 문이 열려 있고, 승차 Entry 트리거 + CheckInsideTriggerVolume 안에 있으며 승차 문턱(Exit)에는 없다.
 * @details 정방향 = Back 문이 승차 문, 역방향 = Front 문이 승차 문. bInXxxEntry / bInXxxExit는 이미 방향에 따른 역할 기준이다.
 */
bool AMetropiaTrainArea::IsBoardingConditionMet() const
{
	if (bBoardingDone || bIsMoveToEnemySpawnArea || TrainPositionState == ETrainPositionState::End)
	{
		return false; // 이미 출발했거나 승차 문이 닫히기 시작함
	}

	const bool bInBoardingEntry = bReverseDirection ? bInFrontEntry : bInBackEntry;
	const bool bInBoardingExit = bReverseDirection ? bInFrontExit : bInBackExit;
	return bInsideTrain && bInBoardingEntry && !bInBoardingExit;
}

/**
 * @brief 하차 조건 : 종점 도착 후 하차 Entry 트리거를 지나갔고, CheckInsideTriggerVolume 안에 없으며 하차 문턱(Exit)에도 없다.
 * @details 정방향 = Front 문이 하차 문, 역방향 = Back 문이 하차 문.
 */
bool AMetropiaTrainArea::IsAlightingConditionMet() const
{
	if (!bWaitingForAlighting)
	{
		return false; // 종점 도착 전이거나 이미 하차 완료
	}

	const bool bInAlightingExit = bReverseDirection ? bInBackExit : bInFrontExit;
	return bAlightingPassed && !bInsideTrain && !bInAlightingExit;
}

void AMetropiaTrainArea::UpdateAlightingPassedLatch()
{
	if (!bWaitingForAlighting)
	{
		bAlightingPassed = false;
		return;
	}

	// 스크린도어가 지정된 열차는 OnAlightingScreenDoorTouched가 래치를 켠다. 여기서는 볼륨 폴백만 처리한다.
	if (HasAlightingScreenDoors())
	{
		return;
	}

	const bool bInAlightingEntry = bReverseDirection ? bInBackEntry : bInFrontEntry;
	if (!bInsideTrain && bInAlightingEntry)
	{
		bAlightingPassed = true;
	}
}

bool AMetropiaTrainArea::HasAlightingScreenDoors() const
{
	return AlightingScreenDoors.ContainsByPredicate([](const AMeropiaScreenDoorActor* ScreenDoor)
	{
		return IsValid(ScreenDoor);
	});
}

void AMetropiaTrainArea::SetAlightingScreenDoorTriggersEnabled(bool bEnabled)
{
	for (AMeropiaScreenDoorActor* ScreenDoor : AlightingScreenDoors)
	{
		if (IsValid(ScreenDoor))
		{
			ScreenDoor->SetPlayerTouchTriggerEnabled(bEnabled);
		}
	}
}

void AMetropiaTrainArea::OnAlightingScreenDoorTouched(AMeropiaScreenDoorActor* ScreenDoor)
{
	if (bIgnorePlayerTriggers || !bWaitingForAlighting)
	{
		return; // 플레이어 감지를 끈 열차이거나, 종점 도착 전이거나 이미 하차 완료
	}

	bAlightingPassed = true;
	RefreshDoorTimers();
}

bool AMetropiaTrainArea::IsPlayerInsideTrainVolume() const
{
	const UWorld* World = GetWorld();
	if (bIgnorePlayerTriggers || !World || !IsValid(CheckInsideTriggerVolume))
	{
		return false;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		if (IsValid(Pawn) && IsLocationInsideTrain(Pawn->GetActorLocation()))
		{
			return true;
		}
	}

	return false;
}

bool AMetropiaTrainArea::IsLocationInsideTrain(const FVector& Location) const
{
	if (!IsValid(CheckInsideTriggerVolume))
	{
		return false;
	}

	const FTransform VolumeTransform = CheckInsideTriggerVolume->GetComponentTransform();
	const FVector Extent = CheckInsideTriggerVolume->GetUnscaledBoxExtent();
	const FVector Local = VolumeTransform.InverseTransformPosition(Location);
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

void AMetropiaTrainArea::UpdateInsideOccupancy()
{
	const bool bInside = IsPlayerInsideTrainVolume();
	if (bInside == bInsideTrain)
	{
		return;
	}

	bInsideTrain = bInside;
	if (bInsideTrain && bWaitingForAlighting)
	{
		bAlightingPassed = false; // 하차 도중 열차 안으로 다시 들어왔으므로 통과 기록을 지운다.
	}
	if (bWaitingForAlighting)
	{
		// 종점에서 열차 밖으로 나가면 시야각이 서서히 돌아오고, 다시 들어오면 다시 없어진다.
		SetTrainVisionRemoved(bInsideTrain);
	}
	RefreshDoorTimers();
}

void AMetropiaTrainArea::SetTrainVisionRemoved(bool bRemoved, bool bImmediate)
{
	if (bRemoved)
	{
		const UWorld* World = GetWorld();
		const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
		if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
		{
			return;
		}

		APawn* Pawn = PlayerController->GetPawn();
		UMetropiaVisionVignetteComponent* VisionVignette = IsValid(Pawn) ? Pawn->FindComponentByClass<UMetropiaVisionVignetteComponent>() : nullptr;
		if (!IsValid(VisionVignette))
		{
			return;
		}

		// 이미 덮어쓴 상태에서 다시 불리면 진입음을 반복하지 않는다. (처음 적용될 때만 재생)
		const bool bWasRemoved = TrainVisionComponent.IsValid();
		TrainVisionComponent = VisionVignette;
		VisionVignette->SetFieldOfViewOverride(TrainVisionHalfAngle, TrainVisionRemoveBlendTime);
		if (!bWasRemoved)
		{
			PlayTrainSound(PlayerEnterSoundID); // 로컬 플레이어에게만 여기까지 온다.
		}
		return;
	}

	if (UMetropiaVisionVignetteComponent* VisionVignette = TrainVisionComponent.Get())
	{
		VisionVignette->ClearFieldOfViewOverride(bImmediate ? 0.f : TrainVisionRestoreBlendTime);

		// 덮어쓴 상태였을 때만 이탈음을 낸다. 이미 풀린 뒤의 중복 호출과 액터가 사라질 때(bImmediate)는 재생하지 않는다.
		if (!bImmediate)
		{
			PlayTrainSound(PlayerExitSoundID);
		}
	}
	TrainVisionComponent.Reset();
}

/**
 * @brief Back 문 쪽 타이머 상태 갱신
 * @details 정방향에서는 승차 조건, 역방향에서는 하차 조건이 만족되면 타이머 동작, 그 외에는 취소한다.
 *          이미 동작 중이면 유지한다.
 */
void AMetropiaTrainArea::UpdateBackEntryTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	if (!(bReverseDirection ? IsAlightingConditionMet() : IsBoardingConditionMet()))
	{
		TimerManager.ClearTimer(BackEntryTimer);
		return;
	}

	if (TimerManager.IsTimerActive(BackEntryTimer))
	{
		return;
	}

	if (BackEntryDelay <= 0.f)
	{
		OnBackEntryTimerEnd();
		return;
	}

	TimerManager.SetTimer(BackEntryTimer, this, &ThisClass::OnBackEntryTimerEnd, BackEntryDelay, false);
}

/**
 * @brief Front 문 쪽 타이머 상태 갱신
 * @details 정방향에서는 하차 조건, 역방향에서는 승차 조건이 만족되면 타이머 동작, 그 외에는 취소한다.
 *          이미 동작 중이면 유지한다.
 */
void AMetropiaTrainArea::UpdateFrontEntryTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	if (!(bReverseDirection ? IsBoardingConditionMet() : IsAlightingConditionMet()))
	{
		TimerManager.ClearTimer(FrontEntryTimer);
		return;
	}

	if (TimerManager.IsTimerActive(FrontEntryTimer))
	{
		return;
	}

	if (FrontEntryDelay <= 0.f)
	{
		OnFrontEntryTimerEnd();
		return;
	}

	TimerManager.SetTimer(FrontEntryTimer, this, &ThisClass::OnFrontEntryTimerEnd, FrontEntryDelay, false);
}

void AMetropiaTrainArea::OnBackCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	Super::OnBackCharacterTriggerBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	if (IsDetectedPlayer(OtherActor))
	{
		// BackCharacterTriggerVolume : 정방향 Entry 역할 / 역방향 Exit 역할
		(bReverseDirection ? bInBackExit : bInBackEntry) = true;
		RefreshDoorTimers();
	}
}

void AMetropiaTrainArea::OnBackCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	Super::OnBackCharacterTriggerEndOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex);

	if (IsDetectedPlayer(OtherActor))
	{
		(bReverseDirection ? bInBackExit : bInBackEntry) = false;
		RefreshDoorTimers();
	}
}

void AMetropiaTrainArea::OnBackExitTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (IsDetectedPlayer(OtherActor))
	{
		// BackExitTriggerVolume : 정방향 Exit 역할 / 역방향 Entry 역할
		(bReverseDirection ? bInBackEntry : bInBackExit) = true;
		RefreshDoorTimers();
	}
}

void AMetropiaTrainArea::OnBackExitTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (IsDetectedPlayer(OtherActor))
	{
		(bReverseDirection ? bInBackEntry : bInBackExit) = false;
		RefreshDoorTimers();
	}
}

void AMetropiaTrainArea::OnFrontCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	Super::OnFrontCharacterTriggerBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	if (IsDetectedPlayer(OtherActor))
	{
		// FrontCharacterTriggerVolume : 정방향 Entry 역할 / 역방향 Exit 역할
		(bReverseDirection ? bInFrontExit : bInFrontEntry) = true;
		RefreshDoorTimers();
	}
}

void AMetropiaTrainArea::OnFrontCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	Super::OnFrontCharacterTriggerEndOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex);

	if (IsDetectedPlayer(OtherActor))
	{
		(bReverseDirection ? bInFrontExit : bInFrontEntry) = false;
		RefreshDoorTimers();
	}
}

void AMetropiaTrainArea::OnFrontExitTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (IsDetectedPlayer(OtherActor))
	{
		// FrontExitTriggerVolume : 정방향 Exit 역할 / 역방향 Entry 역할
		(bReverseDirection ? bInFrontEntry : bInFrontExit) = true;
		RefreshDoorTimers();
	}
}

void AMetropiaTrainArea::OnFrontExitTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (IsDetectedPlayer(OtherActor))
	{
		(bReverseDirection ? bInFrontEntry : bInFrontExit) = false;
		RefreshDoorTimers();
	}
}

void AMetropiaTrainArea::OnBackEntryTimerEnd()
{
	// 문이 닫히기 시작하면 이후에는 문으로 빠져나가지 못하도록 차단 박스로 먼저 막는다.
	SetBackDoorBlockEnabled(true);

	// 운행 중에는 앞문(출구)도 막는다. 원래는 앞문 앞에 서 있을 때만 막혀서, 뒷문으로 타면 운행 내내
	// 앞문 쪽이 열려 있었고 수류탄 백스텝(루트 모션)으로 그 틈을 빠져나갈 수 있었다. ( 261002 : KAN-878 )
	// 도착(End)해서 출구 문이 열릴 때 OnMoveTimelineFinished가 다시 연다.
	SetFrontDoorBlockEnabled(true);
	OnBackEntryDelayCompleted();

	// 정방향에서는 Back 문이 승차 문이므로 이 문이 닫히기 시작하면 출발을 예약한다.
	// 역방향에서는 Back 문이 하차 문이므로 하차 완료를 알린다.
	if (!bReverseDirection)
	{
		bBoardingDone = true;
		SetTrainVisionRemoved(true);
		ScheduleDeparture();
	}
	else
	{
		NotifyPlayerAlighted();
	}
}

void AMetropiaTrainArea::OnFrontEntryTimerEnd()
{
	SetFrontDoorBlockEnabled(true);
	OnFrontEntryDelayCompleted();

	// 역방향에서는 Front 문이 승차 문이다.
	// 정방향에서는 Front 문이 하차 문이므로 하차 완료를 알린다.
	if (bReverseDirection)
	{
		bBoardingDone = true;
		SetTrainVisionRemoved(true);
		ScheduleDeparture();
	}
	else
	{
		NotifyPlayerAlighted();
	}
}

void AMetropiaTrainArea::NotifyPlayerAlighted()
{
	if (!bWaitingForAlighting)
	{
		return; // 종점 도착 전이거나 이미 알림
	}

	bWaitingForAlighting = false;
	SetTrainVisionRemoved(false); // 이후 틱이 꺼지므로 하차 중 해제를 못 탄 경우를 여기서 확정한다.
	SetAlightingScreenDoorTriggersEnabled(false);
	SetActorTickEnabled(false); // note 열차는 더 이상 사용하지 않기때문에 비활성화한다.
	OnAlightingDelayCompleted();
}

/**
 * @brief 승차 문 닫기 시작 후 DepartureDelayAfterBackDoorClose초 뒤에 열차를 출발시킨다.
 */
void AMetropiaTrainArea::ScheduleDeparture()
{
	UWorld* World = GetWorld();
	if (!World || bIsMoveToEnemySpawnArea)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	if (TimerManager.IsTimerActive(DepartureTimer))
	{
		return; // 이미 출발 대기 중
	}

	if (DepartureDelayAfterBackDoorClose <= 0.f)
	{
		StartDepartureToEnemySpawn();
		return;
	}

	TimerManager.SetTimer(DepartureTimer, this, &ThisClass::StartDepartureToEnemySpawn, DepartureDelayAfterBackDoorClose, false);
}

UBoxComponent* AMetropiaTrainArea::GetBackEntryRoleVolume() const
{
	return bReverseDirection ? BackExitTriggerVolume.Get() : BackCharacterTriggerVolume.Get();
}

UBoxComponent* AMetropiaTrainArea::GetBackExitRoleVolume() const
{
	return bReverseDirection ? BackCharacterTriggerVolume.Get() : BackExitTriggerVolume.Get();
}

UBoxComponent* AMetropiaTrainArea::GetFrontEntryRoleVolume() const
{
	return bReverseDirection ? FrontExitTriggerVolume.Get() : FrontCharacterTriggerVolume.Get();
}

UBoxComponent* AMetropiaTrainArea::GetFrontExitRoleVolume() const
{
	return bReverseDirection ? FrontCharacterTriggerVolume.Get() : FrontExitTriggerVolume.Get();
}

// 차단 박스는 실제 문 위치에 붙어 있으므로 방향(bReverseDirection)에 따른 역할 전환이 필요 없다.
// 예전에는 Exit 역할 트리거를 Block으로 바꿨는데, 그러면 트리거를 열차 안쪽으로 넓힐 수 없었다. ( 261109 : 구르기 승차 무시 )
void AMetropiaTrainArea::SetBackDoorBlockEnabled(bool bEnabled)
{
	SetDoorBlockBoxBlockPawn(BackDoorBlockVolume, bEnabled);
}

void AMetropiaTrainArea::SetFrontDoorBlockEnabled(bool bEnabled)
{
	SetDoorBlockBoxBlockPawn(FrontDoorBlockVolume, bEnabled);
}

bool AMetropiaTrainArea::IsDetectedPlayer(const AActor* Actor) const
{
	return !bIgnorePlayerTriggers && IsPlayerActor(Actor);
}

void AMetropiaTrainArea::SetIgnorePlayerTriggers(bool bIgnore)
{
	if (bIgnorePlayerTriggers == bIgnore)
	{
		return;
	}
	bIgnorePlayerTriggers = bIgnore;

	if (!bIgnorePlayerTriggers)
	{
		// 지금 볼륨 안에 있는 플레이어를 다시 반영한다. (타이머도 함께 다시 평가한다.)
		InitTriggerOverlapState();
		return;
	}

	// 이미 쌓인 감지 상태를 지우고, 조건이 사라진 문 타이머는 RefreshDoorTimers가 취소한다.
	bInBackEntry = false;
	bInBackExit = false;
	bInFrontEntry = false;
	bInFrontExit = false;
	bInsideTrain = false;
	bAlightingPassed = false;
	SetTrainVisionRemoved(false);
	RefreshDoorTimers();
}

/**
 * @brief BeginPlay 시점에 이미 볼륨 안에 있는 플레이어를 반영해 상태와 타이머를 초기화한다.
 */
void AMetropiaTrainArea::InitTriggerOverlapState()
{
	auto IsPlayerOverlapping = [this](const UBoxComponent* TriggerBox)
	{
		if (!IsValid(TriggerBox))
		{
			return false;
		}

		TArray<AActor*> OverlappingPawns;
		TriggerBox->GetOverlappingActors(OverlappingPawns, APawn::StaticClass());
		return OverlappingPawns.ContainsByPredicate([this](const AActor* Actor) { return IsDetectedPlayer(Actor); });
	};

	bInBackEntry = IsPlayerOverlapping(GetBackEntryRoleVolume());
	bInBackExit = IsPlayerOverlapping(GetBackExitRoleVolume());
	bInFrontEntry = IsPlayerOverlapping(GetFrontEntryRoleVolume());
	bInFrontExit = IsPlayerOverlapping(GetFrontExitRoleVolume());

	bInsideTrain = IsPlayerInsideTrainVolume();

	RefreshDoorTimers();
}

void AMetropiaTrainArea::OnMoveTimelineFinished()
{
	switch (TrainPositionState)
	{
	case ETrainPositionState::Start:
		{
			// 승차 문 열기 (정방향 = Back 문, 역방향 = Front 문). 문이 열리므로 차단도 해제한다.
			if (bReverseDirection)
			{
				SetFrontDoorBlockEnabled(false);
				PlayExitDoorOpen(false);
			}
			else
			{
				SetBackDoorBlockEnabled(false);
				PlayEntryDoorOpen(false);
			}
			PlayCameraShake(TrainEnterCameraShakeClass);

			// 승차 문이 열렸으므로 승차 조건을 다시 평가한다. (이미 탑승 위치에 있는 경우 대비)
			RefreshDoorTimers();

			// 문 열림과 차단 해제가 끝난 뒤 도착을 알린다. ( 261029 )
			OnTrainArrived.Broadcast();
		}
		break;
	case ETrainPositionState::End:
		{
			// 하차 문 열기 (정방향 = Front 문, 역방향 = Back 문)
			if (bReverseDirection)
			{
				SetBackDoorBlockEnabled(false);
				PlayEntryDoorOpen(false);
			}
			else
			{
				SetFrontDoorBlockEnabled(false);
				PlayExitDoorOpen(false);
			}
			bWaitingForAlighting = true; // 이후 하차 문 타이머가 만료되면 OnAlightingDelayCompleted 호출
			bAlightingPassed = false;
			TrainPositionState = ETrainPositionState::None;
			SetAlightingScreenDoorTriggersEnabled(true); // 켜는 순간 이미 겹쳐 있으면 접촉 핸들러가 바로 호출된다.
			RefreshDoorTimers();
		}
		break;
	case ETrainPositionState::EnemySpawn:
		{
			
		}
		break;
	}
}
