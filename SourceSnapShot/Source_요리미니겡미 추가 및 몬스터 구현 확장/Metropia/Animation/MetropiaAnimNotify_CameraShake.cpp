#include "MetropiaAnimNotify_CameraShake.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

bool UMetropiaAnimNotify_CameraShake::ShouldStartCameraShake(bool bHasCameraShakeClass, bool bHasPlayerCameraManager)
{
	return bHasCameraShakeClass && bHasPlayerCameraManager;
}

void UMetropiaAnimNotify_CameraShake::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!IsValid(MeshComp))
	{
		return;
	}

	const APawn* OwningPawn = Cast<APawn>(MeshComp->GetOwner());
	APlayerController* PlayerController = IsValid(OwningPawn) ? Cast<APlayerController>(OwningPawn->GetController()) : nullptr;
	const bool bHasPlayerCameraManager = IsValid(PlayerController) && PlayerController->PlayerCameraManager != nullptr;

	if (!ShouldStartCameraShake(CameraShakeClass != nullptr, bHasPlayerCameraManager))
	{
		return;
	}

	PlayerController->PlayerCameraManager->StartCameraShake(CameraShakeClass, ScaleMultiplier);
}
