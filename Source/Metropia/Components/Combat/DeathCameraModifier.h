/*
* [260929] 사망 연출 동안 카메라가 사망한 캐릭터를 바라보도록 회전을 보간하는 카메라 모디파이어 추가
* @date 2026-09-29
*/

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "DeathCameraModifier.generated.h"

// @Briefs 보간 비율은 CombatSystemController가 실제 시간으로 계산해 넘긴다. 전역 시간 배율 0에서도 진행하기 위함.
UCLASS()
class METROPIA_API UDeathCameraModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	void SetFocusActor(AActor* InFocusActor);

	// 0이면 원래 카메라 방향, 1이면 대상을 정면으로 바라본다.
	void SetFocusAlpha(float InFocusAlpha);

protected:
	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV,
		FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;

private:
	TWeakObjectPtr<AActor> FocusActor;
	float FocusAlpha = 0.f;
};
