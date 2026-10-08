/*
* [260929] 카메라 위치는 유지하고 회전만 사망한 캐릭터 방향으로 보간
* @date 2026-09-29
*/

#include "DeathCameraModifier.h"

#include "GameFramework/Actor.h"

void UDeathCameraModifier::SetFocusActor(AActor* InFocusActor)
{
	FocusActor = InFocusActor;
}

void UDeathCameraModifier::SetFocusAlpha(float InFocusAlpha)
{
	FocusAlpha = FMath::Clamp(InFocusAlpha, 0.f, 1.f);
}

void UDeathCameraModifier::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV,
	FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	const AActor* Actor = FocusActor.Get();
	if (!IsValid(Actor) || FocusAlpha <= 0.f)
	{
		return;
	}

	const FVector ToFocus = Actor->GetActorLocation() - ViewLocation;
	if (ToFocus.IsNearlyZero())
	{
		return;
	}

	// 매 프레임 들어오는 원래 방향에서 대상 방향으로 구면 보간한다.
	NewViewRotation = FQuat::Slerp(ViewRotation.Quaternion(), ToFocus.ToOrientationQuat(), FocusAlpha).Rotator();
}
