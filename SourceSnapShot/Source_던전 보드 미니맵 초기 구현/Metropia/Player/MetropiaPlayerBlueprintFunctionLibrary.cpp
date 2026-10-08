#include "MetropiaPlayerBlueprintFunctionLibrary.h"
#include "../Character/MetropiaCharacter.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Metropia/Components/Player/MetropiaWorldMinimapComponent.h"

UTextureRenderTarget2D* UMetropiaPlayerBlueprintFunctionLibrary::GetLocalRenderTexture(
	const APawn* MetropiaCharacter, bool& CheckOut)
{
	// Pawn 변환
	if (const AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(MetropiaCharacter))
	{
		if (auto Component = Character->GetComponentByClass<UMetropiaWorldMinimapComponent>())
		{
			if (Component->RenderTarget2D)
			{
				CheckOut = true;
				return Component->RenderTarget2D;
			}
		}
	}
	
	CheckOut = false;
	return nullptr;
}

USceneCaptureComponent2D* UMetropiaPlayerBlueprintFunctionLibrary::GetSceneCaptureComponent2D(const APawn* MetropiaCharacter, bool& CheckOut)
{
	// Pawn 변환
	if (const AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(MetropiaCharacter))
	{
		if (auto Component = Character->GetComponentByClass<UMetropiaWorldMinimapComponent>())
		{
			if (Component->SceneCaptureComponent)
			{
				CheckOut = true;
				return Component->SceneCaptureComponent;
			}
		}
	}
	
	CheckOut = false;
	return nullptr;
}
