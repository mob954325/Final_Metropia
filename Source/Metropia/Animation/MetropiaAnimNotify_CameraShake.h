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

	/**
	 * 조준 방향을 받아, 쉐이크가 그 반대쪽으로 밀리게 할 UserDefined 플레이 스페이스 회전을 구한다.
	 * 쉐이크 패턴은 로컬 +X로만 밀기 때문에, 이 회전의 X축이 곧 밀리는 방향이 된다. ( 260908 : KAN-603 )
	 * 월드 없이 테스트하기 위해 분리한 순수 함수다.
	 */
	static FRotator CalculateShakePlaySpaceRotation(const FVector& AimDirection);

	/**
	 * 흔들림 방향의 기준이 될 조준 방향을 고른다.
	 *
	 * 커서 조준을 못 구하는 순간이 있다(커서가 캐릭터에 겹쳐 방향이 영벡터가 되는 경우 등).
	 * 그때 플레이 스페이스를 CameraLocal로 되돌리면 그 발만 화면 앞쪽으로 밀려서
	 * 방향이 무작위로 튄 것처럼 보인다. 사격 중에는 캐릭터가 조준 방향을 보고 있으므로
	 * 캐릭터 정면으로 폴백해 방향의 일관성을 유지한다. ( 260909 : KAN-603 )
	 */
	static FVector ResolveShakeAimDirection(bool bHasCursorAim, const FVector& CursorAimDirection, const FVector& PawnForward);

	// 몽타주 노티파이 디테일 패널에서 지정할 카메라 쉐이크 클래스
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	// 카메라 쉐이크 강도 배율
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake")
	float ScaleMultiplier = 1.f;
};
