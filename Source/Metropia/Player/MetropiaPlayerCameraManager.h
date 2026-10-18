/**
 * @class : 카메라 셰이크를 얹기 전 시점을 기억하는 카메라 매니저
 * @authors : 이창진
 * @brief :
 * [261012] KAN-944 사격마다 캐릭터가 떨리던 문제. 사격 몽타주의 카메라 셰이크가 화면 시점을 흔들면
 *          커서를 월드로 투영한 조준점도 같이 흔들려, 그 조준점을 따라가는 몸통/상체/레이저가 매 발마다 떨렸다.
 *          셰이크(모디파이어)를 얹기 직전 시점을 남겨 두고, 커서 조준은 그 시점으로 투영한다.
 */

#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "MetropiaPlayerCameraManager.generated.h"

UCLASS()
class METROPIA_API AMetropiaPlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	// 카메라 셰이크 등 모디파이어를 얹기 전 시점. 조준은 이것으로 커서를 투영해야 셰이크에 흔들리지 않는다.
	const FMinimalViewInfo& GetUnmodifiedPOV() const { return UnmodifiedPOV; }

	// 아직 한 번도 카메라를 갱신하지 않았으면 false. 그때는 평소 투영으로 돌아간다.
	bool HasUnmodifiedPOV() const { return bHasUnmodifiedPOV; }

protected:
	virtual void ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

private:
	FMinimalViewInfo UnmodifiedPOV;
	bool bHasUnmodifiedPOV = false;
};
