#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaAnimNotify_CameraShake.generated.h"

class UCameraShakeBase;

/**
 * @brief 발사 몽타주에 붙여 발사 프레임마다 카메라 쉐이크를 재생하는 notify
 * @details 몽타주 노티파이 디테일 패널에서 인스턴스마다 CameraShakeClass/ScaleMultiplier를 다르게 지정할 수 있다.
 */
UCLASS()
class METROPIA_API UMetropiaAnimNotify_CameraShake : public UAnimNotify
{
	GENERATED_BODY()

public:
	// 노티파이 호출 시 소유 폰의 플레이어 컨트롤러를 찾아 카메라 쉐이크를 재생한다.
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	// Notify()가 실제로 쉐이크를 재생할지 판단하는 순수 조건 (테스트 용도로 분리)
	static bool ShouldStartCameraShake(bool bHasCameraShakeClass, bool bHasPlayerCameraManager);

	// 몽타주 노티파이 디테일 패널에서 지정할 카메라 쉐이크 클래스
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	// 카메라 쉐이크 강도 배율
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake")
	float ScaleMultiplier = 1.f;
};
