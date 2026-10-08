/*
* [261001] 탈것 볼륨 안에서 KawaiiPhysics 이동량을 끄는 KawaiiSkelCompMoveScale 추가 (강성근)
*/

/**
 * @class : Animation Blueprint 기본 로직 클래스
 * @details :
 * 		만든 이유? 새로운 Skeletal Mesh의 애니메이션 애셋을 생성할 때
 * 		중복되는 기능을 사용할 수 있게 하기 위함입니다
 * 		아직 내용은 많지 않습니다. 움직임에 대한 로직만 있습니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MetropiaAnimInstance.generated.h"

class UCharacterMovementComponent;
class AMetropiaCharacter;

UCLASS()
class METROPIA_API UMetropiaAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	// 이동 속도 벡터와 액터 정면 기준 이동 방향각(-180~180, 0=정면, 90=우측, -90=좌측, ±180=후방)을 계산합니다.
	// 방향성 BlendSpace(8방향 스트레이프 락커모션)의 Direction 축 입력으로 사용됩니다.
	static float ComputeMovementDirection(const FVector& Velocity, const FRotator& ActorRotation);

	// 조준 포즈 알파를 목표값(조준 중이면 1, 아니면 0)으로 일정 속도로 이동시킵니다.
	// 들어갈 때와 나갈 때 서로 다른 시간을 쓰며, 각 시간은 0↔1 전체 구간을 지나는 데 걸리는 초입니다.
	// 블렌드 시간이 0 이하면 보간 없이 즉시 목표에 도달합니다.
	static float AdvanceAimPoseBlendAlpha(
		float CurrentAlpha,
		bool bWantAimPose,
		float DeltaSeconds,
		float BlendInSeconds,
		float BlendOutSeconds);

	static float ResolveMovementAnimationPlayRate(
		bool bIsReloading,
		float ReloadPlayRate,
		float DefaultPlayRate);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float GroundSpeed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bShouldMove = false;

	// 소유 폰이 AMetropiaCharacter일 때만 유효하다. 전투 캐릭터를 상속하지 않는 폰
	// (AMeropiaCookingLevelCharacter 등)에서는 null이며, 이동 값은 그래도 채워진다.
	// 따라서 ABP 그래프에서 이 변수를 역참조할 때는 유효성 검사를 거쳐야 한다.
	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<AMetropiaCharacter> MetropiaCharacter;

	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<UCharacterMovementComponent> MetropiaCharacterMovementComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsFalling = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Aim", meta=(DisplayName="Is Ranged Aiming"))
	bool bIsRangedAiming = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Movement", meta=(DisplayName="Movement Animation Play Rate"))
	float MovementAnimationPlayRate = 1.f;

	// 재장전 중 하체 8방향 이동 BlendSpace에 적용할 최종 재생속도입니다.
	// 실제 이동속도와 재장전 몽타주 재생속도에는 영향을 주지 않습니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Reload",
		meta=(DisplayName="Reload Lower Body Animation Play Rate", ClampMin="0.0", UIMin="0.0"))
	float ReloadLowerBodyAnimationPlayRate = 0.166667f;

	// 재장전 중인지 여부. 위 ReloadLowerBodyAnimationPlayRate가 실제로 적용되는 조건이다.
	// ABP 프리뷰에서는 재장전을 하지 않으므로 항상 false이고, 그때는 재생속도도 평상시 값이 쓰인다.
	// 재생속도가 안 먹는 것처럼 보일 때 이 값을 먼저 확인하면 된다 (PIE 디버그로 관찰 가능).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Reload", meta=(DisplayName="Is Reloading"))
	bool bIsReloading = false;

private:
	// 재장전 상태가 바뀔 때만 로그를 남기기 위한 직전 프레임 값.
	bool bLoggedReloadState = false;

	// OwnerPawn/MovementComponent 캐시가 비어 있다는 에러를 매 프레임 찍지 않기 위한 플래그.
	bool bLoggedMissingOwnerError = false;

public:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Movement", meta=(DisplayName="Movement Direction"))
	float MovementDirection = 0.f;

	// 조준 포즈를 켜야 하는지. 우클릭 ADS(bIsRangedAiming)와 사격 직후 홀드를 합친 값이다.
	// ABP의 조준 레이어는 bIsRangedAiming이 아니라 이 값을 조건으로 써야 한다 (KAN-420).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Aim", meta=(DisplayName="Should Use Aim Pose"))
	bool bShouldUseAimPose = false;

	// ABP의 Layered blend per bone 웨이트에 직접 물리는 조준 포즈 알파(0~1).
	// bShouldUseAimPose를 시간으로 이징한 값이다. Select Float로 bool을 0/1로 바꿔 물리면
	// 한 프레임에 점프해 팔이 팍 내려가므로, 반드시 이 값을 Blend Weights에 연결해야 한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Aim", meta=(DisplayName="Aim Pose Blend Alpha"))
	float AimPoseBlendAlpha = 0.f;

	// 알파가 0에서 1까지 올라가는 데 걸리는 시간(초). 진입은 사격 몽타주가 덮어주므로 짧게 둔다.
	UPROPERTY(EditAnywhere, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0"))
	float AimPoseBlendInSeconds = 0.06f;

	// 알파가 1에서 0까지 내려가는 데 걸리는 시간(초). 팔이 내려가는 것이 실제로 보이는 구간이다.
	UPROPERTY(EditAnywhere, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0"))
	float AimPoseBlendOutSeconds = 0.35f;

	/**
	 * 상체가 몸통보다 더 돌아야 하는 각도(도, 오른쪽이 +). ( KAN-698 )
	 *
	 * ABP_Byori_Skeleton_AnimBlueprint의 AnimGraph에서 Layered blend per bone과 UpperPose 사이에
	 * Transform (Modify) Bone을 넣고, 본 spine_01_x의 Rotation Yaw에 이 값을 물려야 실제로 돌아간다.
	 * (Rotation Mode = Add to Existing, Rotation Space = Component Space)
	 * 연결하지 않으면 값만 계산되고 화면은 그대로다.
	 *
	 * 본 이름의 _x 접미사에 주의한다. 이 스켈레톤은 spine_01이 아니라 spine_01_x다.
	 * 이름이 틀리면 노드가 오류 없이 조용히 아무것도 하지 않는다.
	 *
	 * 조준 중이 아니면 0이다. 몸통 회전이 느려지는 것이 조준 중일 때뿐이라 그 외에는
	 * 어긋남 자체가 없다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Aim", meta=(DisplayName="Aim Yaw Offset"))
	float AimYawOffset = 0.f;

	/**
	 * 상체를 하늘 쪽으로 트는 각도(도, 음수가 위). 총알 세례 스킬이 켜고 끈다. ( KAN-720 )
	 *
	 * AimYawOffset과 같은 Transform (Modify) Bone에 물려도 되고 노드를 따로 둬도 된다.
	 * Make Rotator의 Y(Pitch)에 연결한다. 본은 spine_01_x다 — 이 스켈레톤은 _x 접미사를 쓰므로
	 * spine_01로 적으면 오류 없이 조용히 아무것도 하지 않는다.
	 *
	 * 조준 중이 아니어도 값이 들어갈 수 있다. 스킬이 명시적으로 켜고 끄는 값이라
	 * AimYawOffset처럼 조준 상태로 게이트하지 않는다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Aim", meta=(DisplayName="Aim Pitch Offset"))
	float AimPitchOffset = 0.f;

	/**
	 * 상체 스파인에 그대로 꽂아 쓰는 회전. ( KAN-720 QA )
	 *
	 * AimYawOffset / AimPitchOffset을 Make Rotator로 조립하면 안 된다. 그 두 값은 액터 기준
	 * 각도인데 Transform (Modify) Bone은 컴포넌트 공간으로 받고, 메시가 yaw -90도로 붙어 있어
	 * 두 공간의 축이 어긋나기 때문이다. 그대로 넣으면 위를 보는 대신 옆으로 접힌다.
	 * 이 값은 그 변환을 C++에서 끝내 둔 것이다. Rotation 핀에 바로 연결하면 된다.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Combat|Aim")
	FRotator UpperBodyAimRotation = FRotator::ZeroRotator;

	/**
	 * KawaiiPhysics 노드의 Skel Comp Move Scale 핀에 연결하는 값.
	 *
	 * 평소에는 (1,1,1)이다. UMetropiaKawaiiMoveIgnoreVolumeComponent 볼륨 안에서는 (0,0,0)이 되어
	 * 열차처럼 캐릭터를 태우고 움직이는 물체의 이동량이 흔들림에 들어가지 않는다.
	 * 노드의 Simulation Space가 Component Space 또는 Base Bone Space일 때만 효과가 있다.
	 * World Space 노드는 이 값을 쓰지 않는다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Physics|Kawaii", meta=(DisplayName="Kawaii Skel Comp Move Scale"))
	FVector KawaiiSkelCompMoveScale = FVector::OneVector;

	// UMetropiaKawaiiMoveIgnoreVolumeComponent가 캐릭터가 들어오고 나갈 때 호출한다.
	// 볼륨이 겹칠 수 있으므로 요청 수를 세어 하나라도 남아 있으면 이동량을 끈다.
	void AddKawaiiMoveIgnoreRequest();
	void RemoveKawaiiMoveIgnoreRequest();

private:
	int32 KawaiiMoveIgnoreRequestCount = 0;
};
