#include "MetropiaResultMapCapture.h"

#include "Components/SceneCaptureComponent2D.h"

AMetropiaResultMapCapture::AMetropiaResultMapCapture()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AMetropiaResultMapCapture::BeginPlay()
{
	Super::BeginPlay();
	
	if (!SceneCapture || !MapActor)
	{
		return;
	}

	SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;

	SceneCapture->ClearShowOnlyComponents();
	SceneCapture->ShowOnlyActorComponents(MapActor);
}
