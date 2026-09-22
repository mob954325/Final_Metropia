#include "MetropiaCookingWidgetController.h"


UMetropiaCookingWidgetController::UMetropiaCookingWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
	
	
}

void UMetropiaCookingWidgetController::BeginPlay()
{
	Super::BeginPlay();

	// ...
}

// void UMetropiaCookingWidgetController::TickComponent(float DeltaTime, ELevelTick TickType,
//                                                      FActorComponentTickFunction* ThisTickFunction)
// {
// 	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
//
// 	// ...
// }

