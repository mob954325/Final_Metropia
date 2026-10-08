#include "MetropiaDeadZoneCamera.h"

#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

AMetropiaDeadZoneCamera::AMetropiaDeadZoneCamera()
{
	PrimaryActorTick.bCanEverTick = true;

	CameraPivot = CreateDefaultSubobject<USceneComponent>(
		TEXT("CameraPivot")
	);
	SetRootComponent(CameraPivot);

	MainCamera = CreateDefaultSubobject<UCameraComponent>(
		TEXT("MainCamera")
	);
	MainCamera->SetupAttachment(CameraPivot);
}

void AMetropiaDeadZoneCamera::BeginPlay()
{
	Super::BeginPlay();
	
	TargetPawn = UGameplayStatics::GetPlayerPawn(this, 0);

	if (!IsValid(TargetPawn))
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MetropiaDeadZoneCamera: Player Pawn을 찾을 수 없습니다.")
		);
		return;
	}

	LookTargetLocation = TargetPawn->GetActorLocation();

	// 이 카메라를 실제 플레이 카메라로 설정
	if (APlayerController* PlayerController =
		UGameplayStatics::GetPlayerController(this, 0))
	{
		PlayerController->SetViewTarget(this);
	}
}

void AMetropiaDeadZoneCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(TargetPawn) || !IsValid(MainCamera))
	{
		return;
	}

	const FVector CameraLocation = MainCamera->GetComponentLocation();
	const FVector PlayerLocation = TargetPawn->GetActorLocation();
	const FVector RelativeLocation = PlayerLocation - LookTargetLocation;
	FVector Overflow = FVector::ZeroVector;

	if (RelativeLocation.X > DeadZoneX)
	{
		Overflow.X = RelativeLocation.X - DeadZoneX;
	}
	else if (RelativeLocation.X < -DeadZoneX)
	{
		Overflow.X = RelativeLocation.X + DeadZoneX;
	}

	if (RelativeLocation.Y > DeadZoneY)
	{
		Overflow.Y = RelativeLocation.Y - DeadZoneY;
	}
	else if (RelativeLocation.Y < -DeadZoneY)
	{
		Overflow.Y = RelativeLocation.Y + DeadZoneY;
	}

	LookTargetLocation += Overflow;

	const FRotator DesiredRotation =
		UKismetMathLibrary::FindLookAtRotation(CameraLocation, LookTargetLocation);

	const FRotator NewRotation = FMath::RInterpTo(
		MainCamera->GetComponentRotation(),
		DesiredRotation,
		DeltaTime,
		FollowSpeed);

	MainCamera->SetWorldRotation(NewRotation);
}
