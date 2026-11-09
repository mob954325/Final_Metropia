/*
* [261029] 조준 리그를 평소에도 IdleAimRigAlpha 세기로 걸고 조준 시 최대로 올리는 설정 추가
* @date 2026-10-29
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

/**
 * 무기 하나의 조준 Control Rig(CR_MetropiaWeaponAim) 설정. ( 261022 : KAN-1031 )
 * 애니메이션 손에서 출발해 총구가 조준점을 보도록 팔을 "조금만" 돌린다(교수님 TopDownAimIK 방식).
 * ABP Class Defaults → Combat|WeaponAimRig → Weapon Aim Rig Settings에서 무기 소켓별로 고친다.
 */
USTRUCT(BlueprintType)
struct FMetropiaWeaponAimRigSettings
{
	GENERATED_BODY()

	// 끄면 이 무기는 애니메이션 자세 그대로(리그 보정 없음).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig")
	bool bEnable = true;

	// 1 = 레이저·탄이 가는 점을 그대로 본다(기본, 레이저와 총열이 항상 일치). 0 = 그 점의 높이를 무시하고 총구 수평.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig", meta = (ClampMin = "0", ClampMax = "1"))
	float PitchFollow = 1.f;

	// 총구 방향 미세 보정(도). 좌우 / 상하.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig")
	float YawOffset = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig")
	float PitchOffset = 0.f;

	// 오른팔꿈치 방향 보정 = 애니메이션 팔꿈치에서 (앞, 바깥, 위) cm만큼 민 점을 본다. 조준 방향 기준. 0이면 애니메이션 그대로.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig")
	FVector RightElbowPole = FVector::ZeroVector;

	// 왼팔꿈치 방향 보정(앞, 바깥, 위 cm). 바깥 = 왼쪽. 0이면 애니메이션 그대로.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig")
	FVector LeftElbowPole = FVector::ZeroVector;

	// 0 = 애니메이션의 양손 관계 그대로(애니메이션이 이 무기를 두 손으로 잘 쥘 때), 1 = 무기 메시 LeftHandGrip 소켓으로 왼손을 옮김.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig", meta = (ClampMin = "0", ClampMax = "1"))
	float LeftGripBlend = 1.f;

	// 오른손(=총) 위치 이동. 조준 방향 기준 (앞, 오른쪽, 위) cm. 긴 총을 몸 쪽으로 당기거나 어깨 높이로 올릴 때.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig")
	FVector HandOffset = FVector::ZeroVector;

	// 왼손 위치 미세 보정(오른손 hand_r 기준 cm).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig")
	FVector LeftGripOffset = FVector::ZeroVector;

	// 팔 IK 세기(0~1).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig", meta = (ClampMin = "0", ClampMax = "1"))
	float RightAlpha = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponAimRig", meta = (ClampMin = "0", ClampMax = "1"))
	float LeftAlpha = 1.f;
};


UCLASS()
class METROPIA_API UMetropiaAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	UMetropiaAnimInstance();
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

	// ---- 무기별 조준 IK ( 261022 : KAN-1031 ) ----
	// ABP의 "무기별 조준 IK" 블록(Blend Poses by Int)에서 몇 번 가지를 쓸지 고르는 순서표.
	// 장착 무기의 소켓 이름이 N번째(0부터)면 가지 N+1을 쓴다. 0번 가지는 IK 없음이다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	TArray<FName> WeaponAimIKSockets = {
		TEXT("Weapon_pistol"), TEXT("Weapon_wp_002"), TEXT("Weapon_wp_003"), TEXT("Weapon_wp_004"), TEXT("Weapon_wp_005"),
		TEXT("Weapon_wp_006"), TEXT("Weapon_wp_007"), TEXT("Weapon_wp_008"), TEXT("Weapon_wp_009"), TEXT("Weapon_wp_010"),
		TEXT("Weapon_wp_011"), TEXT("Weapon_wp_012"), TEXT("Weapon_wp_013"), TEXT("Weapon_wp_014"), TEXT("Weapon_wp_015"),
		TEXT("Weapon_wp_016") };

	// 이 소켓의 무기는 조준 IK를 쓰지 않고 애니메이션 자세 그대로 둔다(0번 가지). 애니메이션이 이미 그 무기를 자연스럽게 쥐는 경우.
	// 총구 방향은 스켈레톤 소켓 회전으로 맞춘다. 권총은 조준 애니메이션이 권총용이라 IK를 걸면 오히려 어색해진다(2026-10-22). ( KAN-1031 )
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	TArray<FName> WeaponAimIKAnimOnlySockets;

	// ---- 무기 조준 Control Rig ( 261022 : KAN-1031, 교수님 TopDownAimIK 방식 ) ----
	// 무기 소켓별 설정. 표에 없는 무기는 기본값(구조체 기본값)을 쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	TMap<FName, FMetropiaWeaponAimRigSettings> WeaponAimRigSettings;

	// 아래는 ABP의 Control Rig 노드 핀에 연결하는 값(매 프레임 계산, 컴포넌트 공간).
	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	FVector AimRigTarget = FVector::ZeroVector;

	// 팔(투본 IK) 목표가 새 위치로 따라가는 빠르기(1/초). 몸이 한 번에 확 돌 때 팔·총이 한 프레임에 튀지 않고 짧게 따라붙는다.
	// 0이면 보간 없이 바로. 몸 회전에는 영향이 없다. ( 261027 : KAN-1086 )
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimRig", meta = (ClampMin = "0.0", UIMin = "0.0", UIMax = "60.0"))
	float AimRigTargetInterpSpeed = 18.f;

	// 조준하지 않을 때의 리그 세기(0~1). 조준 포즈가 켜질수록 1까지 올라간다. 사망·구르기 중에는 0. ( 261029 )
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimRig", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float IdleAimRigAlpha = 1.f;

	// 마시기처럼 상체를 몽타주가 쓰는 동안 조준 리그를 끄고 켜는 데 걸리는 시간(초). 0이면 바로. ( 261104 : 음료 마시기 )
	// 구르기·사망은 바로 끄지만, 마시기는 몽타주 블렌드에 맞춰 팔이 튀지 않게 천천히 뺀다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimRig", meta = (ClampMin = "0.0", UIMin = "0.0", UIMax = "1.0"))
	float UpperBodyActionAimRigBlendSeconds = 0.2f;

	// 상체 동작(마시기) 때문에 리그를 얼마나 끄고 있는지. 0 = 리그 그대로, 1 = 완전히 끔.
	float UpperBodyActionAimRigSuppress = 0.f;

	// 보간 중인 팔 목표(컴포넌트 공간)와 마지막으로 갱신한 프레임. 한 프레임 넘게 끊겼으면(조준 시작 등) 보간 없이 바로 잡는다.
	FVector SmoothedAimRigTarget = FVector::ZeroVector;
	uint64 SmoothedAimRigTargetFrame = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	FTransform AimRigMuzzleInHand = FTransform::Identity;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	FTransform AimRigLeftGripInHand = FTransform::Identity;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	float AimRigLeftGripBlend = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	FVector AimRigRightPole = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	FVector AimRigLeftPole = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	float AimRigRightAlpha = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	FVector AimRigHandOffset = FVector::ZeroVector;

	// 조준 Control Rig가 지금 총구 방향을 맞추고 있는가. 그동안 캐릭터의 총열 기준 상체 보정(근접 yaw/pitch 보정)은 끈다(둘이 싸우지 않게).
	bool IsWeaponAimRigDriving() const { return AimRigRightAlpha > KINDA_SMALL_NUMBER; }

	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimRig")
	float AimRigLeftAlpha = 0.f;

	// Blend Poses by Int의 Active Child Index에 연결한다. 0 = IK 없음.
	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	int32 WeaponAimIKIndex = 0;

	// Two Bone IK의 Alpha에 연결한다. 조준 자세 알파를 따라간다(조준·사격 중에만 켜진다).
	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	float WeaponAimIKAlpha = 0.f;

	// IK 팔 뼈 이름. 어깨(위팔) → 팔꿈치(아래팔) → 손.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	FName AimIKUpperArmBone = TEXT("arm_stretch_r");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	FName AimIKLowerArmBone = TEXT("forearm_stretch_r");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	FName AimIKHandBone = TEXT("hand_r");

	/**
	 * 무기별 Two Bone IK의 Effector Location(컴포넌트 공간)을 만든다. ABP에서 무기마다 이 노드를 하나씩 두고 숫자만 바꾼다.
	 * 어깨에서 마우스 조준점 쪽으로 팔을 뻗은 손 위치 = 어깨 + 조준 방향(좌우·상하 보정) x 팔 길이 x ReachScale + Offset.
	 * @param ReachScale 팔 뻗는 비율. 1이면 지금 팔 길이 그대로, 작을수록 팔을 굽혀 손이 몸 쪽으로 온다.
	 * @param YawOffset 조준 방향 좌우 보정(도). 총이 손에 비스듬히 들려 있어 총구가 옆을 볼 때 맞춘다.
	 * @param PitchOffset 조준 방향 상하 보정(도).
	 * @param Offset 마지막 위치 보정(컴포넌트 공간 cm).
	 */
	UFUNCTION(BlueprintPure, Category = "Combat|WeaponAimIK", meta = (BlueprintThreadSafe))
	FVector MakeWeaponAimEffector(float ReachScale = 1.f, float YawOffset = 0.f, float PitchOffset = 0.f, FVector Offset = FVector::ZeroVector) const;

	/**
	 * 무기별 Two Bone IK의 Joint Target Location(팔꿈치가 향할 쪽, 컴포넌트 공간)을 만든다.
	 * 지금 팔꿈치 위치 + Offset. 팔꿈치를 바깥/아래로 빼려면 Offset을 준다.
	 */
	UFUNCTION(BlueprintPure, Category = "Combat|WeaponAimIK", meta = (BlueprintThreadSafe))
	FVector MakeWeaponAimJointTarget(FVector Offset = FVector::ZeroVector) const;

	// 조준점이 캐릭터(수평)에서 이 거리(cm)보다 가까우면 같은 방향으로 이 거리까지 밀어낸다.
	// 커서가 몸 가까이 오면 어깨→조준점 방향이 옆·아래로 꺾여 팔이 벌어지던 것을 막는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	float AimIKMinTargetDistance = 250.f;

	// 조준 방향이 몸 정면에서 좌우로 이 각도(도)를 넘지 않게 한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	float AimIKMaxYawFromForward = 70.f;

	// ---- 왼손 받침 ----
	// 무기 메시의 왼손 받침 소켓 이름. 무기마다 메시에 이 소켓을 두고 위치를 맞춘다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	FName LeftHandGripSocketName = TEXT("LeftHandGrip");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	FName AimIKLeftLowerArmBone = TEXT("forearm_stretch_l");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	FName AimIKLeftUpperArmBone = TEXT("arm_stretch_l");

	// 왼팔꿈치가 향할 곳 = 왼어깨 + (앞, 바깥, 위) cm. 조준 방향 기준이라 캐릭터가 어디를 보든 같다.
	// 아래(Z)로 크게 빼서 팔꿈치가 떨어져야 위(게임 카메라)에서 봐도 왼팔이 꺾여 보인다(2026-10-22 권총으로 맞춤). 무기별로는 ABP의 Make Weapon Left Hand Joint Target Offset으로 더한다. ( KAN-1031 )
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	FVector AimIKLeftElbowPole = FVector(10.f, 50.f, -90.f);

	// 왼손 Two Bone IK의 Alpha. 무기에 받침 소켓이 있고 조준 중일 때만 켜진다.
	UPROPERTY(BlueprintReadOnly, Category = "Combat|WeaponAimIK")
	float WeaponLeftHandIKAlpha = 0.f;

	/**
	 * 왼손 Two Bone IK의 Effector Location. **오른손(hand_r) 뼈 공간** 값이다(노드의 Effector Location Space = Bone Space, Target = hand_r).
	 * 무기 받침 소켓 위치 + Offset. 오른손 IK가 끝난 포즈를 기준으로 하므로 총을 따라 왼손이 받친다.
	 */
	UFUNCTION(BlueprintPure, Category = "Combat|WeaponAimIK", meta = (BlueprintThreadSafe))
	FVector MakeWeaponLeftHandEffector(FVector Offset = FVector::ZeroVector) const;

	// 왼손 Two Bone IK의 Joint Target(컴포넌트 공간). 왼어깨 + (AimIKLeftElbowPole + Offset)을 조준 방향 기준 (앞, 바깥, 위)로 놓는다.
	UFUNCTION(BlueprintPure, Category = "Combat|WeaponAimIK", meta = (BlueprintThreadSafe))
	FVector MakeWeaponLeftHandJointTarget(FVector Offset = FVector::ZeroVector) const;

	/**
	 * 지금 든 무기의 조준 IK 값(노드 값 + 임시 조절 값 = 최종값, 오차)을 Saved/AimIKTuning/<소켓>.json에 저장한다.
	 * 콘솔 Metropia.AimIK.Save가 부른다. AI(또는 도구)가 이 파일을 읽어 ABP 노드 숫자에 반영한다. ( 261022 : KAN-1031 )
	 * @return 저장한 파일 경로(실패하면 빈 문자열)
	 */
	FString SaveWeaponAimIKTuning() const;

	// UMetropiaKawaiiMoveIgnoreVolumeComponent가 캐릭터가 들어오고 나갈 때 호출한다.
	// 볼륨이 겹칠 수 있으므로 요청 수를 세어 하나라도 남아 있으면 이동량을 끈다.
	void AddKawaiiMoveIgnoreRequest();
	void RemoveKawaiiMoveIgnoreRequest();

private:
	int32 KawaiiMoveIgnoreRequestCount = 0;

	// 조준 IK 계산용 값(컴포넌트 공간). 게임 스레드에서 채우고 애님 노드 함수가 읽는다.
	void UpdateWeaponAimIK(const AMetropiaCharacter* CombatCharacter);
	// 조준 Control Rig 입력 계산 ( KAN-1031 )
	void UpdateWeaponAimRig(const AMetropiaCharacter* CombatCharacter);
	TWeakObjectPtr<const USkeletalMesh> CachedRigWeaponMesh;
	FName CachedRigAttachSocket;
	bool bAimRigHasGrip = false;
	FTransform CachedRigGripInHand = FTransform::Identity;
	FVector AimIKShoulderCS = FVector::ZeroVector;
	FVector AimIKElbowCS = FVector::ZeroVector;
	FVector AimIKHandCS = FVector::ZeroVector;
	FVector AimIKTargetCS = FVector::ZeroVector;
	bool bAimIKValid = false;
	FVector AimIKLeftElbowCS = FVector::ZeroVector;
	FVector AimIKLeftShoulderCS = FVector::ZeroVector;
	// 장착 무기의 왼손 받침 위치(hand_r 뼈 공간). 무기가 바뀔 때만 다시 계산한다.
	FVector LeftHandGripInHandR = FVector::ZeroVector;
	bool bLeftHandGripValid = false;
	TWeakObjectPtr<const USkeletalMesh> CachedGripWeaponMesh;
	FName CachedGripAttachSocket;

	// 디버그 표시용: 애님 노드(무기 가지)가 이번에 넣은 숫자. 콘솔 Metropia.Debug.AimIK 1로 화면에 띄운다. ( KAN-1031 )
	mutable float DebugReachScale = 1.f;
	mutable float DebugYawOffset = 0.f;
	mutable float DebugPitchOffset = 0.f;
	mutable FVector DebugEffectorOffset = FVector::ZeroVector;
	mutable FVector DebugLeftHandOffset = FVector::ZeroVector;
	mutable FVector DebugLeftElbowOffset = FVector::ZeroVector;
	mutable FVector DebugEffectorCS = FVector::ZeroVector;
	FVector AimIKRawTargetWorld = FVector::ZeroVector;
	void DrawWeaponAimIKDebug(const AMetropiaCharacter* CombatCharacter) const;

	// 조절 상태 한 벌(노드 값, 임시 조절 값, 최종값, 오차). 화면 표시와 저장이 같이 쓴다.
	struct FAimIKTuningSnapshot
	{
		FName Socket;
		int32 Branch = 0;
		float NodeReach = 1.f, NodeYaw = 0.f, NodePitch = 0.f;
		FVector NodeOffset = FVector::ZeroVector, NodeLeftOffset = FVector::ZeroVector, NodeLeftElbow = FVector::ZeroVector;
		float TuneReach = 0.f, TuneYaw = 0.f, TunePitch = 0.f;
		FVector TuneOffset = FVector::ZeroVector, TuneLeftOffset = FVector::ZeroVector, TuneLeftElbow = FVector::ZeroVector;
		bool bHasMuzzle = false, bHasGrip = false;
		float YawError = 0.f, PitchError = 0.f, HandResidual = 0.f, LeftDistance = 0.f;
		FVector Muzzle = FVector::ZeroVector, Barrel = FVector::ZeroVector, Grip = FVector::ZeroVector, LeftHand = FVector::ZeroVector;
	};
	FAimIKTuningSnapshot MakeAimIKTuningSnapshot(const AMetropiaCharacter* CombatCharacter) const;

	// 각도 반응 배율 측정: 최종 Yaw/Pitch 값을 바꾸면 총구 오차가 몇 배로 움직이는지(팔이 어깨를 돌며 손목도 같이 돈다).
	// 값이 바뀐 직전·직후 오차를 비교해 구하고, 추천값 = 최종값 + 오차 / 배율로 쓴다.
	mutable float AimIKYawGain = 1.f, AimIKPitchGain = 1.f;
	mutable bool bAimIKYawGainMeasured = false, bAimIKPitchGainMeasured = false;
	mutable float LastFinalYaw = 0.f, LastFinalPitch = 0.f, LastYawError = 0.f, LastPitchError = 0.f;
	mutable bool bHasLastAimIKSample = false;
	mutable FName LastAimIKSampleSocket;
	// 값이 바뀐 직전 상태. 자세가 따라온 뒤(몇 프레임 후) 오차와 비교한다.
	mutable int32 AimIKGainPendingFrames = 0;
	mutable float PendingFromYaw = 0.f, PendingFromPitch = 0.f, PendingFromYawError = 0.f, PendingFromPitchError = 0.f;
};
