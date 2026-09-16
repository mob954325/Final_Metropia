#include "MetropiaAnimNotify_CameraShake.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Character/MetropiaCharacter.h"

bool UMetropiaAnimNotify_CameraShake::ShouldStartCameraShake(bool bHasCameraShakeClass, bool bHasPlayerCameraManager)
{
	return bHasCameraShakeClass && bHasPlayerCameraManager;
}

FRotator UMetropiaAnimNotify_CameraShake::CalculateShakePlaySpaceRotation(const FVector& AimDirection)
{
	// 조준 반대쪽으로 밀어야 한다. 우측을 쏘면 좌측으로, 위쪽을 쏘면 아래쪽으로.
	FVector PushDirection = -AimDirection;

	// 아이소메트릭 시점이라 화면상 상하좌우가 모두 월드 수평 방향이다. 수직 성분은 버린다.
	PushDirection.Z = 0.f;

	if (!PushDirection.Normalize())
	{
		return FRotator::ZeroRotator;
	}

	return PushDirection.Rotation();
}

FVector UMetropiaAnimNotify_CameraShake::ResolveShakeAimDirection(
	bool bHasCursorAim,
	const FVector& CursorAimDirection,
	const FVector& PawnForward)
{
	if (bHasCursorAim && !CursorAimDirection.IsNearlyZero())
	{
		return CursorAimDirection;
	}

	return PawnForward;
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

	// 조준 방향의 반대쪽으로 밀리게 UserDefined 플레이 스페이스로 재생한다. ( 260908 : KAN-603 )
	const AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(OwningPawn);
	if (!IsValid(MetropiaCharacter))
	{
		// 플레이어 캐릭터가 아니면 조준 개념이 없다. 기존 동작 그대로 둔다.
		PlayerController->PlayerCameraManager->StartCameraShake(CameraShakeClass, ScaleMultiplier);
		return;
	}

	// 커서 조준을 못 구한 발만 CameraLocal로 넘기면 그 발의 방향이 튄다.
	// 캐릭터 정면으로 폴백해 항상 같은 좌표계에서 흔들리게 한다. ( 260909 : KAN-603 )
	FVector CursorAimDirection = FVector::ZeroVector;
	const bool bHasCursorAim = MetropiaCharacter->GetRangedAimWorldDirection(CursorAimDirection);

	const FVector AimDirection = ResolveShakeAimDirection(
		bHasCursorAim,
		CursorAimDirection,
		MetropiaCharacter->GetActorForwardVector());

	PlayerController->PlayerCameraManager->StartCameraShake(
		CameraShakeClass,
		ScaleMultiplier,
		ECameraShakePlaySpace::UserDefined,
		CalculateShakePlaySpaceRotation(AimDirection));
}
