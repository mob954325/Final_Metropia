/*
* [261015] KAN-968 모든 Metropia 카메라 쉐이크의 공용 부모. "돌아오는 속도"를 한 칸에서 정한다.
*/

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraShakeBase.h"
#include "MetropiaCameraShake.generated.h"

/**
 * @brief 돌아오는 데 걸리는 시간을 Class Defaults 맨 위 한 칸에서 정하는 카메라 쉐이크
 * @details
 *		기획이 쉐이크 BP를 열었을 때 패턴 안쪽을 뒤지지 않고 이 값 하나만 바꾸면 되게 한다.
 *		- 총 반동처럼 밀렸다 돌아오는 성분(UMetropiaDirectionalCameraShakePattern)이 이 시간에 걸쳐 돌아온다.
 *		- 흔들림이 끝나거나 멈출 때 남은 오프셋도 이 시간 동안 원위치로 돌아온다(UMetropiaReturnCameraShakePattern).
 *		0이면 예전 동작 그대로다.
 *
 *		PrioritizeCategories는 공백으로 카테고리를 나누므로 카테고리 이름에 공백을 넣지 않는다.
 */
UCLASS(Blueprintable, meta=(DisplayName="Metropia Camera Shake", PrioritizeCategories="돌아오는속도조절"))
class METROPIA_API UMetropiaCameraShake : public UCameraShakeBase
{
	GENERATED_BODY()

public:
	UMetropiaCameraShake(const FObjectInitializer& ObjectInitializer);

	// 흔들린 화면이 원래 자리로 돌아오는 데 걸리는 시간(초). 클수록 천천히 돌아온다. 0이면 예전 동작.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="돌아오는속도조절",
		meta=(DisplayName="돌아오는 데 걸리는 시간 (초)", ClampMin="0.0", UIMin="0.0", UIMax="3.0",
			ToolTip="흔들린 화면이 원래 자리로 돌아오는 데 걸리는 시간(초). 클수록 천천히 돌아온다. 0이면 예전 동작."))
	float ReturnTime = 0.f;

	// 패턴이 자기 쉐이크의 돌아오는 시간을 읽는다. Metropia 쉐이크가 아니면 0.
	static float GetReturnTimeOf(const UCameraShakeBase* Shake);
};
