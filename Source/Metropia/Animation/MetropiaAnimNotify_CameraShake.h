#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaAnimNotify_CameraShake.generated.h"

class UCameraShakeBase;
struct FInv_WeaponRecoilFragment;

/**
 * @brief 발사 몽타주에 붙여 발사 프레임마다 카메라 쉐이크를 재생하는 notify
 * @details
 *		몽타주 노티파이 디테일 패널에서 인스턴스마다 CameraShakeClass/ScaleMultiplier를 다르게 지정할 수 있다.
 *
 *		다만 사격 몽타주는 대부분 무기끼리 공유한다(라이플을 빼면 전부 AM_Byori_Ranged_Attack_ 하나다).
 *		그래서 노티파이 값만으로는 무기별로 다른 반동을 줄 수 없다. 장착 무기의
 *		FInv_WeaponRecoilFragment에 값이 있으면 그것을 먼저 쓴다. ( 260918 : KAN-722 )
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
	 * 무기가 지정한 쉐이크 클래스와 노티파이의 클래스 중 실제로 쓸 것을 고른다. ( 260918 : KAN-722 )
	 * 무기 쪽이 비어 있으면 노티파이 값을 그대로 쓴다. 기존 무기는 전부 비어 있으므로 동작이 변하지 않는다.
	 */
	static TSubclassOf<UCameraShakeBase> ResolveCameraShakeClass(
		TSubclassOf<UCameraShakeBase> WeaponShakeClass, TSubclassOf<UCameraShakeBase> NotifyShakeClass);

	/**
	 * 최종 세기 배율. 무기 배율과 노티파이 배율을 곱한다. ( 260918 : KAN-722 )
	 * 곱으로 둔 이유는, 쉐이크 애셋을 새로 만들지 않고 무기 배율만으로 세기를 조절할 수 있게 하기 위해서다.
	 * (샷건은 공용 쉐이크 그대로 2배, 라이플은 0.4배 같은 식)
	 */
	static float ResolveCameraShakeScale(float WeaponShakeScale, float NotifyScaleMultiplier);

	/**
	 * 폰에서 장착 무기의 반동 Fragment를 찾는다. 없으면 nullptr.
	 * 인벤토리는 캐릭터가 아니라 AMetropiaPlayerController가 들고 있다.
	 */
	static const FInv_WeaponRecoilFragment* FindEquippedRecoilFragment(const APawn* OwningPawn);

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
