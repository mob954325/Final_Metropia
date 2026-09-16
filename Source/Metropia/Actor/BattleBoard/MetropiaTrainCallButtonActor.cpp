#include "MetropiaTrainCallButtonActor.h"
#include "Metropia/Actor/Environment/MetropiaTrainArea.h"
#include "Metropia/Actor/Environment/MetropiaTrainTrailActor.h"

AMetropiaTrainCallButtonActor::AMetropiaTrainCallButtonActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	
}

bool AMetropiaTrainCallButtonActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
	{
		return false;
	}
	
	if (!IsValid(TargetTrain))
	{
		return false;
	}
	
	// 열차 부르기 
	TargetTrain->MoveToButtonPoint();
	
	return true;
}
