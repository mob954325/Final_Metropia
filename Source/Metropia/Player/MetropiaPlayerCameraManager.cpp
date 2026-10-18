/**
 * @class : 카메라 셰이크를 얹기 전 시점을 기억하는 카메라 매니저
 * @authors : 이창진
 */

#include "MetropiaPlayerCameraManager.h"

void AMetropiaPlayerCameraManager::ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	// 셰이크는 모디파이어로 얹힌다. 얹기 직전 값이 "흔들리지 않은 카메라"다. ( KAN-944 )
	UnmodifiedPOV = InOutPOV;
	bHasUnmodifiedPOV = true;

	Super::ApplyCameraModifiers(DeltaTime, InOutPOV);
}
