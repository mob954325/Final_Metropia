#include "MetropiaTrainArea.h"

#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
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

	lightMoveSpeedA.GetRichCurve()->AddKey(0.0f, DefaultLightMoveSpeed);
	lightMoveSpeedB.GetRichCurve()->AddKey(0.0f, DefaultLightMoveSpeed);

	lightSplineA = CreateDefaultSubobject<USplineComponent>(TEXT("LightSplineA"));
	lightSplineA->SetupAttachment(RootComponent);

	lightSplineB = CreateDefaultSubobject<USplineComponent>(TEXT("LightSplineB"));
	lightSplineB->SetupAttachment(RootComponent);
}

void AMetropiaTrainArea::BeginPlay()
{
	Super::BeginPlay();

	UpdateShowOnTriggerMeshVisibility(false);

	bWasOverlappingCharacter = HasOverlappingCharacter();
	UpdateMeshVisibility(bWasOverlappingCharacter);

	MoveLightAlongSpline(lightActorA, lightSplineA, lightMoveSpeedA, lightMoveElapsedTime, currentLightDistanceA, 0.0f);
	MoveLightAlongSpline(lightActorB, lightSplineB, lightMoveSpeedB, lightMoveElapsedTime, currentLightDistanceB, 0.0f);
}

void AMetropiaTrainArea::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const bool bHasOverlappingCharacter = HasOverlappingCharacter();
	if (bHasOverlappingCharacter != bWasOverlappingCharacter)
	{
		if (bHasOverlappingCharacter)
		{
			lightMoveElapsedTime = 0.0f;
			PlaySound();	
		}
		else
		{
 			StopSound();
		}

		bWasOverlappingCharacter = bHasOverlappingCharacter;
		UpdateMeshVisibility(bHasOverlappingCharacter);
		UpdateShowOnTriggerMeshVisibility(bHasOverlappingCharacter);
	}

	if (bHasOverlappingCharacter)
	{
		MoveLightAlongSpline(lightActorA, lightSplineA, lightMoveSpeedA, lightMoveElapsedTime, currentLightDistanceA, DeltaTime);
		MoveLightAlongSpline(lightActorB, lightSplineB, lightMoveSpeedB, lightMoveElapsedTime, currentLightDistanceB, DeltaTime);

		lightMoveElapsedTime += DeltaTime;
	}
}

void AMetropiaTrainArea::PlaySound()
{
	switch (SoundType)
	{
		case EMetropiaSoundCategory::AMB:
			UMetropiaSoundFunctionLibrary::PlayAMB(this, SoundID);
			break;
		case EMetropiaSoundCategory::BGM:
			UMetropiaSoundFunctionLibrary::PlayBGM(this, SoundID);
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
		case EMetropiaSoundCategory::BGM:
			UMetropiaSoundFunctionLibrary::StopBGM(this);
			break;
		default:
			break;	
	}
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
	CurrentDistance = FMath::Fmod(
		CurrentDistance + FMath::Max(0.0f, MoveSpeed) * DeltaTime,
		SplineLength);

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
