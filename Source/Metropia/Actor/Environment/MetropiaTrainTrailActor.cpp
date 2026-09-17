#include "MetropiaTrainTrailActor.h"

#include "Components/SplineComponent.h"

AMetropiaTrainTrailActor::AMetropiaTrainTrailActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootComponent"));
	RootComponent = RootSceneComponent;
	
	TrainFollowLine = CreateDefaultSubobject<USplineComponent>(TEXT("TrainFollowLine"));
	TrainFollowLine->SetupAttachment(RootComponent); 
}

void AMetropiaTrainTrailActor::BeginPlay()
{
	Super::BeginPlay();
}

FVector AMetropiaTrainTrailActor::GetSplinePointLocationByIndex(int32 Index) const
{
	if (!TrainFollowLine)
	{
		return FVector::ZeroVector;
	}
	
	if (Index >= TrainFollowLine->GetNumberOfSplinePoints())
	{
		return FVector::ZeroVector;
	}
	
	return TrainFollowLine->GetLocationAtSplinePoint(Index, ESplineCoordinateSpace::World);
}

int AMetropiaTrainTrailActor::GetSplinePointsCount() const
{
	if (!TrainFollowLine)
	{
		return 0;
	}
	
	return TrainFollowLine->GetNumberOfSplinePoints();
}
