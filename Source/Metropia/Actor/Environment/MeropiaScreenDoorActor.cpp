#include "MeropiaScreenDoorActor.h"

AMeropiaScreenDoorActor::AMeropiaScreenDoorActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMeropiaScreenDoorActor::BeginPlay()
{
	Super::BeginPlay();	
}

void AMeropiaScreenDoorActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AMeropiaScreenDoorActor::UpdateHighlightFade()
{
	if (!IsValid(CurrentHighlightMID) || !IsValid(HighlightCurve))
	{
		GetWorldTimerManager().ClearTimer(HighlightTimerHandle);
		return;
	}

	float MinTime = 0.0f;
	float MaxTime = 0.0f;
	HighlightCurve->GetTimeRange(MinTime, MaxTime);

	const float Elapsed = GetWorld()->GetTimeSeconds() - HighlightStartTime;
	const float Time = FMath::Clamp(Elapsed, MinTime, MaxTime);

	float Value = HighlightCurve->GetFloatValue(Time);

	if (!bHighlightFadeIn)
	{
		Value = 1.0f - Value;
	}

	CurrentHighlightMID->SetScalarParameterValue(
		HighlightParameterName,
		Value
	);

	if (Elapsed >= MaxTime)
	{
		GetWorldTimerManager().ClearTimer(HighlightTimerHandle);
	}
}

void AMeropiaScreenDoorActor::StartHighlightFade(UMaterialInstanceDynamic* TargetMID, bool bFadeIn)
{
	if (!IsValid(TargetMID) || !IsValid(HighlightCurve))
	{
		return;
	}

	CurrentHighlightMID = TargetMID;
	bHighlightFadeIn = bFadeIn;

	HighlightStartTime = GetWorld()->GetTimeSeconds();

	GetWorldTimerManager().ClearTimer(HighlightTimerHandle);

	GetWorldTimerManager().SetTimer(
		HighlightTimerHandle,
		this,
		&AMeropiaScreenDoorActor::UpdateHighlightFade,
		0.016f,
		true
	);
}
