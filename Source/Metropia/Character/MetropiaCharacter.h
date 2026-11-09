/*
* [261106] 벽에 가려진 정도로 실루엣 밝기를 바꾸는 OccludedSilhouetteComponent 추가
* @date 2026-11-06
* [261029] 마지막 방향 유지 변수 설명에 몸 중심 바로 위에서만 유지하는 조건 추가
* @date 2026-10-29
* [261028] 조준점과 탄 방향 불일치로 고정 조준 기준 변경 취소, 기존 실제 총구 기준 복원
* [261028] IK 결과와 분리된 캐릭터 기준 조준 위치를 리그·몸통·레이저·탄에 공통 제공
* @date 2026-10-28
* [261027] 조준 카메라 밀기 제거, 조준과 무관한 커서 따라가는 카메라와 조준 FOV 추가(KAN-1086)
* [260929] 사망 흑백 연출 컴포넌트 추가
* @date 2026-09-29
* [260929] 캐릭터 표시 컴포넌트 설명에서 제거된 체력바 역할 정리
*/
// @date 2026-09-29
/**
 * @class : 캐릭터 시스템을 구현하기 위한 클래스
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "Metropia/CollisionChannels.h"
#include "AbilitySystemInterface.h"
#include "GenericTeamAgentInterface.h" // 적이 ai perception을 사용해서 추가함 ( 260519 : 이성호 )
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Interface/MetropiaInteractableInterface.h"
#include "GameFramework/Character.h"
#include "Metropia/Interface/MetropiaNoiseReceiverInterface.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"
#include "Curves/CurveFloat.h"
#include "MetropiaCharacter.generated.h"

struct FMetropiaCameraProfile;
class UMetropiaNoiseComponent;
class UMetropiaMouseBeam;
class UMetropiaWorldMinimapComponent;
class UMetropiaBattleBoardMapComponent;
class UAbilitySystemComponent;
class UMetropiaAbilitySetupComponent;
class UMetropiaAbilitySystemComponent;
class UMetropiaAttributeSet;
class UMetropiaCharacterPresentationComponent;
class UMetropiaCombatMouseChasing;
class UMetropiaCombatComponent;
class UMetropiaInteractionComponent;
class UMetropiaLifeStateComponent;
class UMetropiaRoutingRangeComponent;
class UMetropiaVisionVignetteComponent;
class UMetropiaOccludedSilhouetteComponent;
class UMetropiaDeathGrayscaleComponent;
class UMetropiaHitVignetteComponent;
class UMetropiaHitBlurComponent;
class UMetropiaHitDofComponent;
class UMetropiaLensFlareComponent;
class UMetropiaRollFxComponent;
class UMetropiaCameraDeadZoneComponent;
class UMetropiaJustDodgeComponent;
class UMetropiaSlowMotionComponent;
class UAnimMontage;
class UBoxComponent;
class UCameraComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class USceneComponent;
class USpringArmComponent;

struct FOnAttributeChangeData;

USTRUCT(BlueprintType)
struct FMetropiaEquippedWeaponVisualState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMesh> WeaponMesh = nullptr;

	UPROPERTY()
	FName AttachSocketName{TEXT("WeaponHandSocket")};

	UPROPERTY()
	bool bHasWeaponMesh = false;
};

UCLASS()
class METROPIA_API AMetropiaCharacter : public ACharacter, public IAbilitySystemInterface,
                                        public IMetropiaCombatInterface, public IMetropiaInteractableInterface,
                                        public IGenericTeamAgentInterface, public IMetropiaNoiseReceiverInterface
{
	GENERATED_BODY()

public:
	AMetropiaCharacter();

	virtual void PostInitProperties() override;

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	void RequestNameTagRefresh();

	void FaceTargetLocation(const FVector& TargetLocation);
	bool CanServerStartComboAttack(const FGameplayTag& MontageTag) const;
	void BroadcastComboAttackMontage(UAnimMontage* Montage, const FGameplayTag& MontageTag);

	UFUNCTION(BlueprintCallable, Category="Combat|Weapon")
	// 무기는 캐릭터 스켈레톤의 무기별 소켓(Weapon_wp_003 등)에 그대로 붙는다. 위치 조정은 소켓에서 한다. ( 261022 : KAN-1031 )
	void SetEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName);
	
	UFUNCTION(BlueprintCallable, Category="Combat|Weapon")
	USkeletalMeshComponent* GetWeaponMeshComponent(); // note : muzzle notify에서 무기 메쉬를 찾기 위한 함수가 필요해서 추가 ( 260616 : 이성호 )

	// 장착 무기가 붙은 소켓 이름(Weapon_wp_003 등). 무기가 없으면 None. ABP 무기별 조준 IK가 가지를 고를 때 쓴다. ( 261022 : KAN-1031 )
	FName GetEquippedWeaponSocketName() const { return EquippedWeaponVisualState.bHasWeaponMesh ? EquippedWeaponVisualState.AttachSocketName : NAME_None; }

	UFUNCTION(BlueprintPure, Category="Character|Outline")
	USkeletalMeshComponent* GetCharacterOutlineMeshComponent() const;

	UFUNCTION(BlueprintPure, Category="Vision")
	UMetropiaVisionVignetteComponent* GetVisionVignetteComponent() const;

	UFUNCTION(BlueprintPure, Category="Vision")
	UMetropiaDeathGrayscaleComponent* GetDeathGrayscaleComponent() const;

	UFUNCTION(BlueprintPure, Category="Vision")
	UMetropiaHitVignetteComponent* GetHitVignetteComponent() const;

	UFUNCTION(BlueprintPure, Category="Combat")
	UMetropiaHitBlurComponent* GetHitBlurComponent() const;

	UFUNCTION(BlueprintPure, Category="Combat")
	UMetropiaHitDofComponent* GetHitDofComponent() const;

	UFUNCTION(BlueprintPure, Category="Camera")
	UMetropiaCameraDeadZoneComponent* GetCameraDeadZoneComponent() const;

	UFUNCTION(BlueprintCallable, Category="Combat|Weapon")
	void ClearEquippedWeaponMesh();

	UFUNCTION(BlueprintCallable, Category="Combat|Aim")
	void SetRangedAiming(bool bInRangedAiming);

	UFUNCTION(BlueprintPure, Category="Combat|Aim")
	bool IsRangedAiming() const { return bIsRangedAiming; }

	/**
	 * 마우스 조준점을 향하는 수평 방향(정규화)을 돌려준다. 구할 수 없으면 false.
	 * 조준 카메라 오프셋과 카메라 쉐이크 방향이 같은 값을 쓰도록 여기 하나로 모았다. ( 260908 : KAN-603 )
	 * 아이소메트릭 시점이라 화면상 상하좌우가 모두 월드 수평 방향이므로 Z는 버린다.
	 */
	UFUNCTION(BlueprintPure, Category="Combat|Aim")
	bool GetRangedAimWorldDirection(FVector& OutDirection) const;

	// 지금 이 순간의 마우스 조준점(몸통 회전·레이저와 같은 하이브리드 조준점). 로컬 플레이어가 아니면 false. ( KAN-787 )
	// 탄이 발동 시점에 받아 둔 옛 조준점 대신 이것을 써서, 빠르게 돌리며 쏠 때도 레이저와 같은 방향으로 나가게 한다.
	// OutCursorLocation을 주면 커서가 실제로 가리키는 지점(보통 바닥)도 돌려준다. 근접 조준이 이것을 겨눈다. ( KAN-944 )
	// OutUnpushedCursorDistance를 주면 MinAimDistance로 밀어내기 전 중심→커서 수평 거리(cm)를 돌려준다.
	// 레이저가 이 값이 MinAimDistance 안이면 꺼진다.
	bool GetMouseAimTargetLocation(FVector& OutTargetLocation, float AimHeightOffset = 100.f, FVector* OutCursorLocation = nullptr,
		float* OutUnpushedCursorDistance = nullptr) const;

	float GetMinAimDistance() const { return MinAimDistance; }

	/**
	 * 몸통이 수평으로 바라볼 지점. 몸통 회전(UMetropiaCombatMouseChasing)과 상체 yaw가 같이 쓴다. ( KAN-944 )
	 *
	 * 가슴 높이 조준점은 카메라→커서 광선을 가슴 높이에서 자른 점이라, 바닥 커서보다 카메라 쪽으로
	 * 수십 cm 당겨져 있다. 멀면 상관없지만 가까우면 그 점이 몸 옆이나 뒤로 넘어가, 몸은 엉뚱한 쪽을 보고
	 * 레이저는 커서로 가서 서로 갈라졌다. 가까울수록(숙임 비율만큼) 바닥 커서 쪽을 본다. 멀면 예전과 같다.
	 */
	bool GetMouseAimFacingLocation(FVector& OutFacingLocation) const;

	// 가슴 높이 조준점과 바닥 커서 사이에서 수평 위치만 섞는다. NearWeight 1이면 커서, 0이면 조준점. 높이는 조준점. 월드 없이 테스트한다.
	static FVector ComputeAimFacingLocation(const FVector& AimLocation, const FVector& CursorLocation, float NearWeight);

	/**
	 * 상체가 몸통보다 더 돌아야 하는 각도(도). ABP가 이 값만큼 스파인을 돌린다. ( KAN-698 )
	 *
	 * 조준 중에는 몸통이 초당 AimingRotationInterpSpeed로만 따라오므로, 그 사이 조준 방향과
	 * 총이 향한 방향이 어긋난다. 레이저가 총열이 아니라 총 옆구리에서 꺾여 나가 보이는 것이
	 * 그 어긋남이다. 상체를 먼저 돌려 총이 즉시 커서를 겨냥하게 만든다.
	 */
	UFUNCTION(BlueprintPure, Category="Combat|Aim")
	float GetAimYawOffset() const;

	/**
	 * 조준하려는 yaw를 "총이 실제로 향할 수 있는" yaw로 잘라 돌려준다. 레이저와 탄이 같이 쓴다.
	 *
	 * 상체 오프셋이 차이를 다 덮으면 넣은 값이 그대로 나온다(= 커서 방향). 상한을 넘는
	 * 만큼만 잘려서 총열을 따른다. 그래서 레이저와 탄이 언제나 총이 향한 곳으로 나간다.
	 *
	 * 총구 소켓의 회전을 쓰지 않는 이유가 있다. 무기마다 MuzzleSocket 회전이 제각각이라
	 * (SKM_wp_002/wp_003은 총열 반대쪽을 본다) 소켓 forward를 믿으면 그 무기는 뒤로 쏜다.
	 * 지금까지 소켓의 위치만 쓰고 회전은 쓰지 않아 드러나지 않았던 문제다.
	 *
	 * 커서를 다시 묻지 않고 넘겨받은 값만 자르는 형태인 이유는, 어빌리티가 서버에서도 돌기
	 * 때문이다. 커서는 로컬에만 있으므로 여기서 조회하면 서버에서 엉뚱한 방향이 된다.
	 */
	UFUNCTION(BlueprintPure, Category="Combat|Aim")
	float ClampAimYawToVisual(float DesiredAimYaw) const;

	// 가까운 조준 반경(cm). 레이저(UMetropiaMouseBeam)와 탄(UMetropiaRangedAttack)이 같은 값을 읽는다. ( KAN-825 )
	float GetCloseAimRadius() const { return CloseAimRadius; }

	/**
	 * 상체를 하늘 쪽으로 트는 각도(도, 음수가 위)를 설정한다. 스킬이 켜고 끈다. ( KAN-720 )
	 *
	 * yaw 오프셋(KAN-698)과 달리 이것은 회전 지연을 보정하는 것이 아니다. 하늘을 보고 쏘는
	 * 포즈를 의도적으로 만드는 값이라, KAN-698의 결론이 어떻게 나든 영향받지 않는다.
	 */
	UFUNCTION(BlueprintCallable, Category="Combat|Aim")
	void SetSkyAimPitchOffset(float InPitchOffset);

	UFUNCTION(BlueprintPure, Category="Combat|Aim")
	float GetAimPitchOffset() const { return AimPitchOffset; }

	// 허리가 접혀 보이지 않도록 상한 안으로 자른다. 월드 없이 테스트하기 위해 분리했다.
	static float ClampAimPitchOffset(float PitchOffset, float MaxOffsetDegrees);

	/**
	 * 지금 커서 조준점을 겨누려면 상체를 위아래로 몇 도 틀어야 하는지(도, 음수가 아래). ( KAN-944 )
	 *
	 * 커서가 가까울수록 조준점이 가슴보다 아래에 있어 아래로 숙여야 한다. 숙이지 않으면 레이저가
	 * 커서가 아니라 정면으로 나간다. 상체(ABP의 UpperBodyAimRotation)와 근접 레이저/탄이 같은 값을 쓴다.
	 * 피벗을 총구가 아니라 캐릭터 기준 고정점으로 두는 이유는, 총구는 상체를 숙이면 같이 움직여
	 * 각도가 다시 바뀌는 되먹임으로 떨리기 때문이다. 보간하지 않으므로 레이저가 늦게 따라오지 않는다.
	 * 로컬 플레이어가 아니거나 조준점이 없으면 0.
	 */
	float GetNearAimPitchDegrees() const;

	// 조준 Control Rig(무기 조준 IK)가 지금 총구 방향을 맞추고 있는가. ( KAN-1031 )
	bool IsWeaponAimRigDriving() const;

	// 구르기 자세가 화면에 남아 있는지(태그 또는 구르기 몽타주 블렌드 아웃 중). 레이저를 끄는 데 쓴다. ( KAN-1049 )
	bool IsRollingVisually() const { return IsRollingForAimCorrection(); }

	/**
	 * 총구가 겨눌 지점. 레이저/탄/상체가 모두 이 점을 쓴다. ( KAN-944 )
	 *
	 * 커서까지의 바닥 거리로 NearAimPitchCurve를 읽어 "총구가 얼마나 내려다볼지"를 정하고, 그 각도로
	 * 카메라→커서 광선과 만나는 점을 돌려준다. 그래서 레이저는 화면상 정확히 커서에서 끝나고,
	 * 숙이는 정도는 거리에 따라 곡선대로 천천히 바뀐다. 예전처럼 반경 경계에서 가슴 높이 점→바닥 점으로
	 * 목표를 바꾸면 그 짧은 구간에서 상체가 확 숙였다. 로컬 플레이어가 아니거나 커서를 못 읽으면 false.
	 */
	bool GetCurvedMuzzleAimLocation(const FVector& MuzzleLocation, FVector& OutTarget) const;

	/**
	 * 앞 벡터 근접 조준(bBendUpperBodyForNearAim=false)의 목표점. 월드 없이 테스트한다. ( 261019 )
	 * CloseBlendAlpha 0(반경 안): 총구 높이에서 정면 수평으로. 1(반경 밖): AimLocation 그대로. 사이는 두 방향을 섞는다.
	 */
	static FVector ComputeForwardNearAimTarget(const FVector& MuzzleLocation, const FVector& AimLocation, const FVector& Forward, float CloseBlendAlpha);

	/**
	 * 캐릭터에 너무 가까운 커서는 겨누지 않는다. 커서(바닥)가 중심에서 MinDistance 안이면 두 조준점을
	 * 같은 방향 원 가장자리로 민다. ( KAN-944 )
	 *
	 * 아주 가까이 겨누면 레이저가 발밑 땅에 꽂혀 어색했다. 방향은 커서를 따르므로 커서가 몸을 가로지르면
	 * 몸통이 바로 뒤로 돈다(UMetropiaCombatMouseChasing의 90도 스냅). 높이는 그대로 두고, 가슴 높이 점이
	 * 바닥 점에서 기울어 있던 만큼(카메라 광선 기울기)은 가장자리에서 그대로, 중심으로 갈수록 0으로 줄인다.
	 * 그래야 경계에서 이어지고, 중심 근처에서 방향이 카메라 쪽으로 쏠리지 않는다.
	 * FallbackDirection은 커서가 정확히 중심일 때 쓸 방향(보통 정면). MinDistance가 0 이하면 아무것도 안 한다.
	 * HoldDirection을 주면 커서 방향 대신 그 방향으로 민다. 원 안에서는 조준을 유지하려는 것이다. ( 261027 : KAN-1074 )
	 * bForceInside면 바닥 거리와 상관없이 원 안으로 보고 민다. 원 판정을 화면에서 따로 했을 때 쓴다.
	 */
	static void PushAimOutOfMinDistance(
		const FVector& CenterLocation, const FVector& FallbackDirection, float MinDistance,
		FVector& InOutAimLocation, FVector& InOutCursorLocation, const FVector* HoldDirection = nullptr, bool bForceInside = false);

	// 곡선 자리에 쓰는 기본 숙임 비율. 350cm에서 0으로 시작해 30cm에서 1이 되는 S자(smoothstep). 월드 없이 테스트한다.
	static float ComputeDefaultNearAimPitchWeight(float Distance);

	// 숙임 비율(0~1)로 총구 pitch를 정한다. 0이면 가슴 높이 조준점(FarPitch), 1이면 -MaxDegrees.
	// 바닥 커서 지점(FloorPitch)보다 가파르면 레이저가 커서 앞 바닥에 꽂히므로 거기서 자른다.
	static float ComputeCurvedAimPitch(float FarPitch, float FloorPitch, float MaxDegrees, float Weight);

	// 거리별 숙임 상한(도). StartDistance 밖은 MaxDegrees, MinDistance 이하는 MaxDegrees + ExtraDegrees, 그 사이는 S자. 월드 없이 테스트한다.
	static float ComputeNearAimMaxPitch(float MaxDegrees, float ExtraDegrees, float MinDistance, float StartDistance, float Distance);

	// 피벗에서 조준점을 보는 pitch를 ±MaxDegrees로 자른다. MaxDegrees가 0 이하면 0. 월드 없이 테스트한다.
	// 총구/스파인을 못 읽을 때의 대체 계산이다.
	static float ComputeNearAimPitch(const FVector& PivotLocation, const FVector& AimLocation, float MaxDegrees);

	/**
	 * 근접 조준 자세 보정(pitch/yaw 공용)의 한 프레임 갱신. 월드 없이 테스트한다. ( KAN-967 )
	 * bHoldPose(구르는 중)면 Current를 그대로 둔다 -- 뒹구는 총열을 잰 값은 쓰레기라 쌓이면 착지 뒤 상체가 젖혀진다.
	 * 아니면 bRestart(조준을 막 시작)일 때 Measured로 바로 잡고, 그 외에는 Speed로 걸러 따라간다.
	 */
	static float StepNearAimCorrection(float Current, float Measured, bool bRestart, bool bHoldPose, float DeltaSeconds, float Speed);

	/**
	 * 근접 조준 보정을 멈춰야 하는지. 월드 없이 테스트한다. ( KAN-967 )
	 * 구르기 어빌리티는 몽타주 블렌드 아웃이 "시작될 때" 끝나 State_Rolling이 먼저 빠진다. 그 뒤에도 화면은
	 * 일어서는 자세라, 구르기 몽타주가 조금이라도 섞여 있는 동안(RollMontageWeight > 0)은 계속 멈춘다.
	 */
	static bool ShouldHoldNearAimCorrection(bool bHasRollingTag, float RollMontageWeight);

	// 구르기 어빌리티가 지금 재생한 몽타주를 알린다. 블렌드 아웃까지 근접 조준 보정을 멈추는 데 쓴다. ( KAN-967 )
	void SetRollMontageForAimHold(UAnimMontage* InRollMontage) { RollMontageForAimHold = InRollMontage; }

	/**
	 * 상체를 몇 도 돌려야 총열 연장선이 목표를 지나는지(도, 음수가 아래). ( KAN-944 )
	 *
	 * 상체는 스파인 본을 축으로 돈다. 총열은 그 축에서 떨어져 있고, 조준 자세가 총을 이미 아래로 들고 있기도 해서
	 * 축→목표 각도만큼 돌리면 몸이 레이저보다 더 숙여 보였다(총열 위 대각선으로 레이저가 나감).
	 * 축을 원점으로 한 수직 단면(앞, 위)에서 "돌리기 전 총열 직선(총구 위치 + 기울기)을 θ만큼 돌리면 목표를 지난다"를 풀면
	 * θ = atan2(Up, Forward) - 총열기울기 - asin(c / 거리), c = 총열 직선이 축에서 떨어진 거리(부호 포함)다.
	 * ±MaxDegrees로 자르고, MaxDegrees가 0 이하면 0.
	 */
	/**
	 * 위에서 본 평면에서 상체를 몇 도 더 돌려야(yaw, 도) 총열 직선이 목표를 지나는지. ( KAN-944 )
	 * ComputeBarrelAimPitch와 같은 풀이를 수평면(앞, 오른쪽)에서 한다. 셋 다 스파인 축 기준 벡터이고, 높이는 무시한다.
	 * 총구가 몸 옆에 있고 조준 자세의 총 모델도 옆으로 틀어져 있어, 몸 중심만 돌리면 레이저가 총에서 옆으로 꺾였다.
	 */
	static float ComputeBarrelAimYaw(const FVector& PivotToTarget, const FVector& PivotToMuzzle, const FVector& BarrelForward);

	static float ComputeBarrelAimPitch(
		float TargetForward, float TargetUp,
		float NeutralMuzzleForward, float NeutralMuzzleUp, float NeutralBarrelPitchDegrees,
		float MaxDegrees);

	// ABP가 조준 포즈를 켜야 하는지. 우클릭 조준, 사격 홀드, 스킬의 하늘 조준 중 하나라도
	// 켜져 있으면 true. 상태가 없는 순수 함수라 월드 없이 테스트한다.
	static bool ComputeShouldUseAimPose(bool bIsRangedAiming, bool bIsFireAimPose, bool bIsSkyAimPose);

	/**
	 * 저스트 회피가 성공했을 때 캐릭터가 할 일을 한 번에 한다. 무적, 스태미나 환급, 연출.
	 *
	 * 어빌리티가 세 곳을 따로 부르지 않게 모아 둔 이유는, 수치와 컴포넌트를 캐릭터가
	 * 들고 있기 때문이다. 보상을 바꿀 때 어빌리티를 건드릴 일이 없다.
	 *
	 * @param RefundBase 환급 비율을 곱할 기준값. 구르기가 쓴 스태미나 비용을 넘긴다.
	 */
	void OnJustDodgeSucceeded(float RefundBase);

	/**
	 * 저스트 무적을 건다. 지속 시간이 지나면 타이머가 자동으로 푼다.
	 *
	 * 이 타이머는 게임 시간으로 돈다(연출 컴포넌트와 달리 실제 시간이 아니다). 즉 슬로우모션이
	 * 도는 동안 무적이 실제 초로는 더 오래 간다. 의도한 것이다 -- 무적의 목적이 "흘리기로 한
	 * 그 공격"을 덮는 것이고, 그 공격도 함께 느려지기 때문이다.
	 */
	void StartJustDodgeInvulnerability();

	// 스태미나를 돌려준다. 최대치를 넘지 않는다.
	void RestoreStamina(float Amount);

	// 돌려줄 양. 비율을 0~1로 자른다. 월드 없이 테스트하기 위해 분리했다.
	static float ComputeStaminaRefund(float Cost, float Ratio);

	/**
	 * 하늘 사격 반동을 한 번 준다. 상체가 확 젖혀졌다가 시간에 따라 제자리로 돌아온다. ( KAN-720 )
	 *
	 * 몽타주를 쓰지 않는 이유가 있다. 사격 몽타주에는 총알을 스폰하는 노티파이가 붙어 있어서
	 * 그대로 재생하면 하늘 사격에 실제 탄이 나간다. 상체 각도만 흔들면 탄 없이 느낌만 남는다.
	 *
	 * @param PitchKick 위로 젖혀지는 각도
	 * @param YawKick 좌우로 흔들리는 각도. 매 발 부호를 바꾸면 지터처럼 보인다.
	 */
	void AddSkyAimRecoil(float PitchKick, float YawKick);

	/** 남은 반동을 즉시 없앤다. 스킬이 끝날 때 부른다. */
	void ClearSkyAimRecoil();

	// 반동이 0으로 돌아오는 계산. 월드 없이 테스트하기 위해 분리했다.
	static float DecayRecoil(float Current, float DeltaSeconds, float RecoverySpeed);

	/**
	 * 상체를 틀 회전을 애님 그래프가 쓰는 컴포넌트 공간 기준으로 만든다. ( KAN-720 QA )
	 *
	 * 왜 따로 만드는가. Transform (Modify) Bone은 회전을 컴포넌트 공간으로 받는데,
	 * 캐릭터 메시는 보통 yaw -90도로 붙어 있어 컴포넌트 공간의 축이 액터 축과 다르다.
	 * 그 상태에서 FRotator의 Pitch(정의상 Y축 회전)를 그대로 주면 캐릭터의 정면 축을
	 * 중심으로 돌아서 위를 보는 대신 옆으로 접힌다. 실제로 그렇게 접혔다.
	 *
	 * 그래서 액터 기준의 오른쪽/위 축을 메시 로컬로 옮긴 뒤 그 축을 중심으로 돌린다.
	 * 메시가 어떤 각도로 붙어 있어도 결과가 같다.
	 *
	 * @param MeshRelativeRotation 스켈레탈 메시 컴포넌트의 상대 회전
	 * @param YawOffsetDegrees 좌우 오프셋(양수가 오른쪽)
	 * @param PitchOffsetDegrees 상하 오프셋(양수가 위)
	 */
	static FRotator ComputeUpperBodyAimRotation(
		const FRotator& MeshRelativeRotation, float YawOffsetDegrees, float PitchOffsetDegrees);

	/** 애님 그래프가 스파인에 그대로 꽂아 쓰는 회전. yaw와 pitch를 합쳐서 준다. */
	FRotator GetUpperBodyAimRotation() const;

	/**
	 * 총열이 실제로 향한 월드 yaw. 애니메이션이 만들어 낸 결과를 그대로 읽는다. ( KAN-698 후속 )
	 *
	 * ClampAimYawToVisual은 총열 각도를 ActorYaw + 상체 오프셋으로 "예측"한다. 그런데 최종
	 * 총열 각도에는 그 시점 로코모션 포즈가 총을 들고 있는 각도까지 섞여 있어서, 휙 도는
	 * 동안 예측이 실제와 크게 벌어진다. 레이저가 총 옆으로 꺾여 나가 보이는 것이 그 차이다.
	 *
	 * 총열 축은 소켓 "회전"에서 얻는다. 축 자체는 이쪽이 정확하다. 문제는 부호뿐이라
	 * (wp_002/wp_003은 소켓 yaw가 0인데 총열은 -X를 본다) 앞뒤만 "무기 원점 -> 총구"
	 * 벡터로 바로잡는다. 그 벡터를 축으로 직접 쓰면 그립 오프셋 때문에 위로 들려 있어
	 * 무기가 기울 때 yaw가 흔들린다. 아이소메트릭 시점이라 yaw만 쓴다.
	 *
	 * @return 무기가 없거나 총구가 원점 바로 위라 수평 방향을 정할 수 없으면 false.
	 */
	UFUNCTION(BlueprintPure, Category="Combat|Aim")
	bool GetWeaponBarrelWorldYaw(float& OutYaw) const;

	// 총열이 지금 향한 월드 방향(정규화, 무기마다 다른 소켓 부호를 바로잡은 값). 근접 pitch가 총 기울기를 잴 때 쓴다. ( KAN-944 )
	bool GetWeaponBarrelWorldForward(FVector& OutForward) const;

	/**
	 * 몸통 yaw와 조준 yaw의 차를 상한 안으로 잘라 돌려준다. 월드 없이 테스트하기 위해 분리했다.
	 * 각도 경계(0/360)를 넘어갈 때 먼 쪽으로 돌지 않도록 최단 회전각으로 계산한다.
	 */
	static float ComputeAimYawOffset(float ActorYaw, float DesiredAimYaw, float MaxOffsetDegrees);

	// 사격 순간 호출. 조준 포즈 홀드를 처음부터 다시 시작한다.
	void BeginFireAimPose();

	// 마지막 사격(BeginFireAimPose) 후 지난 시간(초). 쏜 적이 없으면 매우 큰 값. 레이저가 반동 중 깜빡이지 않게 쓴다. ( KAN-944 )
	float GetSecondsSinceFire() const;

	// ABP가 조준 포즈를 켜야 하는지. 우클릭 조준 중이거나 사격 홀드 중이면 true.
	bool ShouldUseAimPose() const;

	UFUNCTION(BlueprintCallable, Category="Combat|Movement")
	void SetCombatReloading(bool bInCombatReloading);

	UFUNCTION(BlueprintPure, Category="Combat|Movement")
	bool IsCombatReloading() const { return bIsCombatReloading; }

	// 총을 한 발 쏠 때마다 원거리 어빌리티가 부른다. FiringMoveSlowDuration 동안 이동 속도를 줄인다. ( KAN-794 )
	void NotifyWeaponFired();

	UFUNCTION(BlueprintCallable, Category="Combat|Movement")
	void SetRunning(bool bInRunning);

	UFUNCTION(BlueprintPure, Category="Combat|Movement")
	bool IsRunning() const { return bIsRunning; }

	UFUNCTION(BlueprintPure, Category="Combat|Stamina")
	bool CanStartRunning() const;

	UFUNCTION(BlueprintPure, Category="Combat|Stamina")
	float GetStamina() const;

	UFUNCTION(BlueprintPure, Category="Combat|Stamina")
	float GetMaxStamina() const;

	UFUNCTION(BlueprintPure, Category="Combat|Stamina")
	bool CanAffordStaminaCost(float Cost) const;

	bool TryConsumeStamina(float Amount);

	UFUNCTION(BlueprintPure, Category="Combat|Movement")
	float GetCombatMoveAnimationPlayRate() const;

	UFUNCTION()
	void TryCreateBattleBoardMap(); // note : GameMode에서 호출하려고 public으로 수정함 ( 260604 : 이성호 )
	
	// 복도 카메라 적용 함수
	UFUNCTION(BlueprintCallable, Category="Combat|Camera")
	void ApplyCameraProfile(const FMetropiaCameraProfile& Profile);

	// 기본 카메라로 복귀 함수
	UFUNCTION(BlueprintCallable, Category="Combat|Camera")
	void RestoreDefaultCameraProfile();

	void UpdateCameraProfile(float DeltaTime); // 카메라 목표 프로파일로 업데이트

	UPROPERTY(EditAnywhere, Category="Character|Outline")
	bool bEnableOccludedSilhouette = true;

	UPROPERTY(EditAnywhere, Category="Character|Outline", meta=(ClampMin="0", ClampMax="255", EditCondition="bEnableOccludedSilhouette"))
	int32 OccludedSilhouetteStencilValue = 2;
	
	UFUNCTION(BlueprintPure, Category="Combat")
	static FGameplayTagContainer GetHitAbilityCancelExclusionTags();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void OnRep_Controller() override;
	virtual void PawnClientRestart() override;

	// IMetropiaCombatInterface 선언부
	virtual TArray<FMontageTagContainer> GetAttackMontages_Implementation() override;
	virtual FMontageTagContainer GetMontageTagContainersByTag_Implementation(const FGameplayTag& MontageTag) override;
	virtual FVector GetCombatSocketLocation_Implementation(const FGameplayTag& MontageTag) override;
	virtual bool IsDead_Implementation() const override;
	virtual void Die_Implementation(AActor* SourceActor) override;
	virtual void OnHit_Implementation(AActor* SourceActor, AActor* TargetActor) override;
	virtual bool IsInvulnerable_Implementation() const override;


	// IMetropiaInteractableInterface 선언부
	virtual TArray<FInteractionMontageContainer> GetInteractionMontages_Implementation() override;
	virtual FInteractionMontageContainer GetInteractionMontageByTag_Implementation(const FGameplayTag& InteractionTag) override;
	virtual FVector GetInteractionSocketLocation_Implementation(const FGameplayTag& InteractionTag) override;
	
	// IMetropiaNoiseReceiverInterface 선언부
	virtual void OnNoiseDetected_Implementation(ENoiseType noiseType, const FSubwayLocationData& emitLocation) override;
	
	// Ai Perception에 사용할 id getter/setter
	virtual void SetGenericTeamId(const FGenericTeamId& TeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;

	static bool HasEnoughStamina(float CurrentStamina, float Cost);
	static bool ShouldRegenerateStamina(float TimeSinceLastConsumption, float RegenDelaySeconds);
	static float ApplyStaminaRegen(float CurrentStamina, float MaxStamina, float DeltaTime, float RegenRatePerSecond);
	static bool ShouldUnlockRunReentry(float CurrentStamina, float MaxStamina, float ReentryThresholdPercent);
	static bool ComputeCanStartRunning(float CurrentStamina, bool bIsAiming, bool bIsReentryLocked);
	static float ComputeCombatMoveSpeedMultiplier(
		bool bIsReloading,
		bool bIsAiming,
		bool bIsRunning,
		float ReloadMult,
		float AimMult,
		float RunMult,
		float WalkMult);

	// 사격 조준 포즈 홀드를 DeltaTime만큼 차감한다. 0 아래로 내려가지 않는다.
	static float AdvanceFireAimPoseHold(float RemainingSeconds, float DeltaTime);

	// GAS 초기화와 시작 Ability / Attribute 적용
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaAbilitySetupComponent> AbilitySetupComponent;

	// 공격 몽타주, 무기 소켓, 바라보기 같은 전투 기능 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCombatComponent> CombatComponent;

	// 상호작용 몽타주와 상호작용 소켓 조회 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaInteractionComponent> InteractionComponent;

	// 죽음 상태와 래그돌 처리 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaLifeStateComponent> LifeStateComponent;

	// 외형 갱신과 네임태그 담당
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCharacterPresentationComponent> PresentationComponent;

	// 로컬별로 가지는 월드미니맵용 리소스 모음 컴포넌트입니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaWorldMinimapComponent> WorldMinimapComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abilities")
	TObjectPtr<UMetropiaAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abilities")
	TObjectPtr<UMetropiaAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	TObjectPtr<USkeletalMeshComponent> Weapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USkeletalMeshComponent> CharacterOutline;

	// Dungeon 레벨의 맵 기능 관련 컴포넌트 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaBattleBoardMapComponent> BattleBoardMap;

	// 마우스 커서 방향으로 무기 MuzzleSocket에서 나가는 나이아가라 빔
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaMouseBeam> MouseBeamComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCombatMouseChasing> CombatMouseChasingComponent;

	/**
	 * 캐릭터를 따라다니는 마우스 조준판이다. MouseAim 채널만 막는다. ( KAN-795 )
	 *
	 * 예전에는 레벨에 고정 높이의 Floor_BlockVolume을 깔아 두고 커서가 거기 맞게 했다.
	 * 그런데 맵이 지하로 내려가면 캐릭터보다 위에 있는 그 판에 커서가 먼저 맞아 조준이 틀어졌다.
	 * 판을 캐릭터 발밑에 붙여 두면 높이가 바뀌어도 늘 캐릭터 높이에서 조준점을 잡는다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> MouseAimPlaneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaRoutingRangeComponent> RoutingRangeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaVisionVignetteComponent> VisionVignetteComponent;

	// 벽에 가려진 정도를 MPC_OccludedSilhouette에 써서 실루엣 밝기·진하기를 바꾼다. ( 261106 )
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaOccludedSilhouetteComponent> OccludedSilhouetteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaDeathGrayscaleComponent> DeathGrayscaleComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaHitVignetteComponent> HitVignetteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaHitBlurComponent> HitBlurComponent;

	// 맞을수록 스택이 쌓여 초점이 흐려진다. 플레이어가 맞았을 때만 반응한다 (KAN-710).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaHitDofComponent> HitDofComponent;

	// 몬스터가 화면에 처음 들어왔을 때 렌즈 플레어를 터뜨린다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaLensFlareComponent> LensFlareComponent;

	// 구르기 연출(땅 차기 / 바디 트레일 / 잔상 / 착지 더스트). ( KAN-712 )
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaRollFxComponent> RollFxComponent;

	// 저스트 회피 판정 창. 적 몽타주의 노티파이가 이 컴포넌트에 창을 연다. ( KAN-724 )
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaJustDodgeComponent> JustDodgeComponent;

	// 저스트 성공 연출(전역 시간 딥 + 소유자 가속). ( KAN-724 )
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaSlowMotionComponent> SlowMotionComponent;

	// 캐릭터가 조금 움직이는 동안은 화면을 붙들어 두고, 멀어지면 천천히 따라간다. ( KAN-723 )
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaCameraDeadZoneComponent> CameraDeadZoneComponent;

	/**
	 * 상체 에임 오프셋의 상한(도). 이 각도를 넘는 차이는 몸통 회전이 따라잡는다.
	 * 크게 잡을수록 총이 커서를 빨리 겨냥하지만, 허리가 꺾여 부러진 것처럼 보이기 시작한다.
	 * 0으로 두면 기능이 꺼진다(예전 동작과 같아진다).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", ClampMax="90.0", UIMin="0.0", UIMax="90.0"))
	float MaxAimYawOffsetDegrees = 40.f;

	/**
	 * 상체 pitch 오프셋의 상한(도). 넘으면 허리가 접힌 것처럼 보인다.
	 * 0으로 두면 기능이 꺼진다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", ClampMax="90.0", UIMin="0.0", UIMax="90.0"))
	float MaxAimPitchOffsetDegrees = 80.f;

	/**
	 * 가까운 조준 반경(cm). 커서가 캐릭터 중심에서 이 거리 안이면 커서 지점 대신
	 * 커서가 실제로 가리키는 지점(보통 바닥)을 겨눠 쏜다. 상체도 그 지점을 보도록 숙인다. 레이저와 탄이 같이 따른다. ( 260930 : KAN-825, KAN-944 )
	 * 키우면 가까운 조준이 더 넓은 범위에서 직선으로 나가고, 그만큼 레이저가 커서를 정확히 지나지 않는 범위도 넓어진다.
	 * 0으로 두면 꺼진다(항상 커서 지점을 겨눈다).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0", UIMax="500.0", ForceUnits="cm"))
	float CloseAimRadius = UMetropiaMathLibrary::DefaultCloseAimRadius;

	/**
	 * 커서가 가까울 때(CloseAimRadius 안) 상체를 숙여 바닥 커서를 겨눌지. ( 261019 )
	 * false: 예전처럼 총구 높이에서 캐릭터 정면(앞 벡터)으로 수평으로 쭉 쏜다. 상체를 숙이지 않는다. 레이저·탄이 같이 따른다.
	 * true : KAN-944 동작. 커서까지 거리에 따라 상체를 숙이고 레이저·탄이 바닥 커서를 겨눈다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim")
	bool bBendUpperBodyForNearAim = false;

	/**
	 * 커서까지의 바닥 거리(cm, X)에 따라 얼마나 숙일지(0~1, Y). 1이면 MaxNearAimPitchDegrees까지 숙인다. ( KAN-944 )
	 * 커브 에디터에서 키와 탄젠트를 직접 만져 숙이는 속도를 맞춘다. 키가 없으면 기본 S자(350cm→30cm)를 쓴다.
	 * 기울기가 가파른 구간이 "확 숙이는" 구간이다. 넓고 완만하게 둘수록 천천히 숙인다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim")
	FRuntimeFloatCurve NearAimPitchCurve;

	// 상체 pitch가 도는 축 본. ABP의 Transform (Modify) Bone과 같은 본이어야 각도가 맞는다. ( KAN-944 )
	// 이 스켈레톤은 _x 접미사를 쓴다. 본을 못 찾으면 아래 NearAimPitchPivotHeight 대체 계산으로 돌아간다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim")
	FName UpperBodyAimPivotBoneName = TEXT("spine_01_x");

	// 근접 조준 pitch 대체 계산의 피벗 높이(cm, 캐릭터 중심 기준). 총구나 축 본을 못 읽을 때만 쓴다. ( KAN-944 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(UIMin="-100.0", UIMax="150.0", ForceUnits="cm"))
	float NearAimPitchPivotHeight = 40.f;

	// 근접 조준으로 상체를 위아래로 트는 상한(도). 발밑을 찍어도 허리가 접히지 않게 한다. 0이면 꺼진다(예전처럼 수평). ( KAN-944 )
	// 40도는 머리가 가슴에 파묻혀 인사하는 자세가 됐다. 덜 숙여도 레이저는 화면상 커서에서 끝난다(끝점이 바닥 위로 뜰 뿐).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", ClampMax="80.0", UIMin="0.0", UIMax="80.0"))
	float MaxNearAimPitchDegrees = 25.f;

	// 이 거리(cm, 캐릭터 중심→바닥 커서) 안의 커서는 겨누지 않고 같은 방향 가장자리로 민다. 0이면 꺼진다. ( KAN-944 )
	// 커서가 이 안에 있는 동안 레이저는 꺼진다(아예 포인팅하지 않는다). 몸통은 커서 쪽으로 돈다.
	// 키우면 가까이 겨눌 때 레이저가 땅에 꽂히는 일이 줄고, 커서가 몸을 지날 때 더 일찍 뒤로 돈다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0", UIMax="300.0", ForceUnits="cm"))
	float MinAimDistance = 100.f;

	// MinAimDistance 원의 중심 본. 원은 화면에서 이 본을 중심으로 그린 원이다. ( 261027 : KAN-1074 )
	// 발밑(액터 중심)에서 바닥 커서까지 잰 월드 거리는 기울어진 카메라로 보면 원이 찌그러져, 화면 아래쪽은 너무 넓고 위쪽은 너무 좁았다.
	// 반지름은 이 본 깊이에서 MinAimDistance(cm)가 화면에서 차지하는 길이다. 본이 없으면 액터 위치를 쓴다.
	// 이 스켈레톤에는 pelvis가 없어 골반 자리인 root_x(척추·허벅지의 부모)를 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim")
	FName MinAimCircleBoneName = TEXT("root_x");

	// 원 경계 여유(cm). 원 밖으로 나간 커서는 반지름보다 이만큼 더 들어와야 다시 원 안이 된다.
	// 경계에서 안/밖을 오가며 레이저가 이전 방향으로 잠깐 튀는 것을 막는다. ( 261027 : KAN-1074 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0", UIMax="60.0", ForceUnits="cm"))
	float MinAimDistanceHysteresis = 20.f;
	// 커서가 화면에서 MinAimCircleBoneName 중심 원 안인지와, 중심에서 커서까지 거리(cm 환산)를 구한다. 화면을 못 쓰면 false.
	bool ComputeScreenMinAimDistance(const APlayerController* PlayerController, float& OutDistance) const;

	/** 화면상 커서가 몸 중심에서 이 거리(cm) 안이면 방향을 정할 수 없어 마지막 방향을 유지한다. ( 261023 : KAN-1031 ) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Aim")
	float ScreenAimHoldDistance = 20.f;

	bool GetScreenAimDirection(const FVector& MuzzleLocation, const FVector& AimLocation, const FVector& CursorLocation, FVector& OutDirection, FVector* OutMuzzleDirection = nullptr) const;
	mutable FVector LastScreenAimDirection = FVector::ZeroVector;

	// 커서가 MinAimDistance 원 밖에 있던 마지막 방향(수평). 원 안에서는 이 방향 조준을 유지한다. ( 261027 : KAN-1074 )
	// 예전에는 원 안에서도 커서 방향으로 밀어내, 커서가 몸을 지나면 조준이 반대쪽으로 획 돌았다.
	// 원 안이어도 커서가 몸 중심 바로 위(ScreenAimHoldDistance)가 아니면 지금 커서 방향으로 갱신한다. ( 261029 )
	mutable FVector LastOutsideMinAimDirection = FVector::ZeroVector;
	// 마지막으로 읽은 커서가 MinAimDistance 원 안이었는지. GetScreenAimDirection이 같은 원으로 방향을 붙잡는 데 쓴다.
	mutable bool bCursorInsideMinAim = false;
	// 지난 프레임 GetScreenAimDirection이 방향을 붙잡고 있었는지. 원 밖으로 나온 첫 프레임을 알아내 바로 돌린다.
	mutable bool bScreenAimWasHeld = false;
	mutable FVector SmoothedScreenAimDirection = FVector::ZeroVector;
	mutable uint64 ScreenAimFrame = 0;

	// 마지막 순간(커서가 아주 가까움) 상한 위로 더 숙이는 각도(도). 0이면 꺼진다. ( KAN-944 )
	// 레이저가 꺼지는 가까운 구역에서 25도로 멈추면 총은 거의 정면이라 발밑 커서를 겨누는 느낌이 안 났다.
	// NearAimFinalLookDownDistance부터 S자로 붙어 MinAimDistance에서 전부 더해진다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", ClampMax="30.0", UIMin="0.0", UIMax="30.0"))
	float NearAimFinalLookDownDegrees = 12.f;

	// 위 추가 숙임이 시작되는 거리(cm, 캐릭터 중심→바닥 커서). MinAimDistance 이하면 추가 숙임이 꺼진다. ( KAN-944 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0", UIMax="400.0", ForceUnits="cm"))
	float NearAimFinalLookDownDistance = 200.f;

	// 숙임 비율(NearAimPitchCurve 결과)이 따라가는 속도(1/초). 가까이서 커서를 조금만 움직여도 거리가 크게 바뀌어
	// 상체가 출렁였다. 비율만 거르므로 레이저 끝은 늦지 않고 늘 커서에 붙어 있다. 0이면 거르지 않는다. ( KAN-944 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0", UIMax="30.0"))
	float NearAimPitchWeightSpeed = 8.f;

	// 지난번 ABP에 넘긴 상체 pitch(반동 포함, 도). 지금 보이는 총은 이만큼 숙인 자세라,
	// 근접 pitch는 여기에 "총열이 목표를 지나려면 더 돌릴 양"을 더해 구한다. ( KAN-944 )
	mutable float LastAppliedUpperBodyPitch = 0.f;

	// NearAimPitchCurve를 읽는다. 키가 없으면 ComputeDefaultNearAimPitchWeight.
	float EvaluateNearAimPitchWeight(float Distance) const;

	// 위 비율을 NearAimPitchWeightSpeed로 거른 값. 한 프레임에 여러 번(레이저/탄/상체) 불려도 한 번만 거른다. ( KAN-944 )
	float GetSmoothedNearAimPitchWeight(float Distance) const;
	mutable float SmoothedNearAimPitchWeight = 0.f;
	mutable uint64 SmoothedNearAimPitchWeightFrame = 0;

	// 이 거리에서 쓸 숙임 상한(도) = MaxNearAimPitchDegrees + 마지막 추가 숙임. 비율과 같은 속도로 걸러 출렁이지 않게 한다. ( KAN-944 )
	float GetNearAimMaxPitchDegrees(float Distance) const;
	mutable float SmoothedNearAimMaxPitch = 0.f;
	mutable uint64 SmoothedNearAimMaxPitchFrame = 0;

	// 지난번 ABP에 넘긴 상체 yaw 오프셋(도). 좌우 보정이 지금 보이는 총열 기준으로 더 돌릴 양을 더할 때 쓴다. ( KAN-944 )
	mutable float LastAppliedUpperBodyYaw = 0.f;

	// 상체 yaw = 몸 중심 기준 오프셋(GetAimYawOffset) + 이 좌우 보정(도). 실제 총열이 목표를 지나도록 매 프레임 측정해 거른 값. ( KAN-944 )
	mutable float NearAimYawCorrection = 0.f;
	mutable uint64 NearAimYawCorrectionFrame = 0;

	// 위 좌우 보정을 구한다. 조준 자세에서만 부른다. 총/스파인/커서를 못 읽으면 0.
	// AimYawOffset: 이번 프레임 GetAimYawOffset() 값(부르는 쪽이 한 번 구해 넘긴다).
	float GetNearAimYawCorrection(float AimYawOffset) const;

	// 구르기 자세가 화면에 남아 있는지(블렌드 아웃 포함). 근접 조준 보정이 구르기 모션의 총열을 재지 않도록 막는 데 쓴다. ( KAN-967 )
	bool IsRollingForAimCorrection() const;

	TWeakObjectPtr<UAnimMontage> RollMontageForAimHold;

	// 좌우 보정의 상한(도). 조준 자세의 총 모델이 옆으로 틀어진 만큼을 덮되, 몸이 과하게 비틀려 보이지 않게 자른다. ( KAN-944 )
	UPROPERTY(EditAnywhere, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0", UIMax="60.0"))
	float MaxNearAimYawCorrectionDegrees = 25.f;

	// 근접 pitch = 축→목표 각도 + 이 자세 보정(도). 실제 총열이 목표를 지나도록 매 프레임 측정해 거른 값. ( KAN-944 )
	mutable float NearAimPoseCorrection = 0.f;
	mutable uint64 NearAimPoseCorrectionFrame = 0;

	// 위 자세 보정이 따라가는 속도(1/초). 낮을수록 사격 반동 애니메이션에 상체가 덜 움찔하고, 높을수록 몸과 레이저가 빨리 맞는다. ( KAN-944 )
	UPROPERTY(EditAnywhere, Category="Combat|Aim", meta=(ClampMin="0.1", UIMin="0.1", UIMax="30.0"))
	float NearAimPoseCorrectionSpeed = 8.f;

	// 지금 적용 중인 상체 pitch 오프셋. SetSkyAimPitchOffset으로만 바뀐다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Aim")
	float AimPitchOffset = 0.f;

	// ---- 커서 따라가는 카메라 ( 261027 : KAN-1086 ) ------------------------
	// 조준 여부와 상관없이, 마우스가 있는 화면 쪽으로 카메라가 움직여 그쪽 시야를 더 보여 준다.
	// (예전 "조준 중에만 조준 방향으로 120cm 미는" 기능은 없앴다.)
	// 이동량 = (화면 중앙 아래 바닥점 → 커서 아래 바닥점) x 강도. 커서가 캐릭터(화면 중앙)에서 멀수록 더 많이 간다.
	// 카메라가 움직여도 화면 중앙과 커서 사이 바닥 거리는 그대로라, 따라간 만큼 다시 밀리는 되먹임이 없다.

	// 끄면 카메라가 커서를 따라가지 않는다(데드존만 남는다).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Cursor Follow")
	bool bEnableCursorFollowCamera = true;

	// 커서까지 바닥 거리 중 카메라가 따라가는 비율(0~1). 멀미가 나면 낮춘다. 0.25면 화면 끝 커서까지 거리의 1/4만큼 간다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Cursor Follow", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float CursorFollowStrength = 0.25f;

	// 화면 가운데 데드존 반지름(화면 세로 절반 대비 비율). 커서가 이 안이면 카메라는 정중앙을 본다.
	// 밖으로 나가면 경계에서 0부터 시작해 커서가 멀수록 더 따라간다. 0.4면 1080p에서 중앙 반경 216px. ( KAN-1086 그림 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Cursor Follow", meta=(ClampMin="0.0", ClampMax="1.5", UIMin="0.0", UIMax="1.0"))
	float CursorFollowDeadZone = 0.4f;

	// 카메라가 커서 쪽으로 갈 수 있는 최대 거리(cm). 0 이하면 제한 없음.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Cursor Follow", meta=(ClampMin="0.0", UIMin="0.0", ForceUnits="cm"))
	float CursorFollowMaxDistance = 400.f;

	// 카메라가 목표 위치로 따라가는 속도(1/초). 낮을수록 부드럽고 늦게 따라간다. 0이면 즉시.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Cursor Follow", meta=(ClampMin="0.0", UIMin="0.0", UIMax="20.0"))
	float CursorFollowInterpSpeed = 4.f;

	// ---- 조준 FOV ( 261027 : KAN-1086 ) -----------------------------------
	// 조준하는 동안 FOV에 더할 값(도). 음수면 줌 인(화면이 커진다). 0이면 조준해도 FOV가 그대로다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim", meta=(UIMin="-40.0", UIMax="40.0", ForceUnits="deg"))
	float RangedAimFOVOffset = -10.f;

	// 켜면 조준 줌이 화면 중앙(캐릭터)이 아니라 커서 쪽으로 확대된다. 커서 아래 지점이 화면에서 제자리에 남는다. ( KAN-1086 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim")
	bool bZoomTowardCursor = true;

	// 조준 FOV로 바뀌는 속도(1/초). 0이면 즉시.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim", meta=(ClampMin="0.0", UIMin="0.0", UIMax="20.0"))
	float RangedAimFOVInterpSpeed = 8.f;

	/**
	 * 커서 조준점을 구할 때 쓰는 트레이스 채널이다.
	 *
	 * 반드시 MouseAim이어야 한다. 캐릭터 발밑에 붙은 보이지 않는 조준판(MouseAimPlaneComponent,
	 * MouseAimOnly 프로파일)만 이 채널을 막는다. ( KAN-795 전에는 레벨의 Floor_BlockVolume이었다 ) Visibility로 재면 그 판을 통과해
	 * 엉뚱한 지점을 집으므로, 몸통·탄·레이저가 겨누는 곳과 상체가 겨누는 곳이 갈라진다.
	 * 실제로 그 어긋남이 총이 조준 방향에서 6~34도 빗나가 보이는 증상이었다. ( 260917 )
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim")
	TEnumAsByte<ECollisionChannel> RangedAimCameraTraceChannel = ECC_MouseAim;

	// 조준판을 발바닥에서 얼마나 아래에 둘지. 예전 Floor_BlockVolume(바닥 0, 판 -30)과 같은 조준 높이가 나오게 30으로 둔다. ( KAN-795 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim", meta=(ClampMin="0.0", UIMin="0.0"))
	float MouseAimPlaneDepthBelowFeet = 30.f;

	// 조준판 XY 반경(cm). 화면 끝 커서까지 덮을 만큼 넉넉히 둔다. ( KAN-795 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|Ranged Aim", meta=(ClampMin="1000.0", UIMin="1000.0"))
	float MouseAimPlaneHalfExtent = 30000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float CombatBaseRunSpeed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float RangedAimMoveSpeedMultiplier = 0.3f;

	// 사격 중 이동 속도 배율. 한 발 쏜 뒤 FiringMoveSlowDuration 동안 현재 배율과 이 값 중 작은 쪽을 쓴다. ( KAN-794 )
	// 덕코프처럼 쏘는 동안 느려져서, 마우스 에임(레이저)과 실제 탄 방향이 덜 벌어진다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float FiringMoveSpeedMultiplier = 0.3f;

	// 마지막 발사 후 감속이 유지되는 시간(초). 연사하면 발사마다 다시 늘어난다. ( KAN-794 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float FiringMoveSlowDuration = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float ReloadingMoveSpeedMultiplier = 0.166667f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float RangedAimMoveAnimationPlayRateMultiplier = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float ReloadingMoveAnimationPlayRateMultiplier = 0.166667f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float WalkMoveSpeedMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float RunMoveSpeedMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float WalkMoveAnimationPlayRateMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Movement", meta=(ClampMin="0.0", UIMin="0.0"))
	float RunMoveAnimationPlayRateMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Stamina", meta=(ClampMin="0.0", UIMin="0.0"))
	float RunStaminaDrainPerSecond = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Stamina", meta=(ClampMin="0.0", UIMin="0.0"))
	float StaminaRegenDelaySeconds = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Stamina", meta=(ClampMin="0.0", UIMin="0.0"))
	float StaminaRegenPerSecond = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Stamina", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0"))
	float RunReentryStaminaPercentThreshold = 0.3f;

	// 적 aiperction 탐지를 위한 team id
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data")
	FGenericTeamId MyTeamID;
	
	// 카메라 변수 ( 20260707 : 이성호 )
	float TargetArmLength = 0.f;				// 현재 스프링암 거리
	float TargetFOV = 0.f;						// 현재 fov
	FRotator TargetCameraRotation = FRotator::ZeroRotator;	// 현재 회전

	float DefaultArmLength = 0.f;				// 기본 스프링암 거리
	float DefaultFOV = 0.f;						// 기본 fov
	FRotator DefaultCameraRotation = FRotator::ZeroRotator;		// 기본 카메라 회전
	
	float DefaultCameraBlendSpeed = 5.f;		// 기본 블렌드 속도	
	float CameraBlendSpeed = 5.f;				// 카메라 블렌드 속도
	bool bHasCapturedCameraDefaults = false;	// 기본 카메라 값 캐싱 여부

private:
	void RefreshPresentation();
	void ApplyEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName);

	// 무기 메시는 애님이 있거나 물리로 떨어질 때만 틱한다. 장착·사망 때 다시 판단한다. ( 261019 )
	void RefreshWeaponTickState();
	void UpdateMouseBeamEnabled();
	void UpdateRangedAimCameraOffset(float DeltaTime);
	// 커서 따라가는 카메라의 목표 월드 오프셋(바닥 평면). 커서를 못 읽으면 직전 값을 돌려준다. ( KAN-1086 )
	// OutZoomOffset: 조준 줌을 커서 쪽으로 하기 위한 이동. 보간하지 않고 바로 더한다.
	FVector ComputeCursorFollowCameraOffset(FVector& OutZoomOffset);
	FVector LastCursorFollowCameraOffset = FVector::ZeroVector;
	FVector LastCursorZoomCameraOffset = FVector::ZeroVector;
	// 직전 프레임에 더한 줌 이동분. 따라가기 보간의 시작점에서 빼야 줌이 보간에 섞이지 않는다.
	FVector CachedZoomOffset = FVector::ZeroVector;
	// 프로파일 FOV(복도 등)와 조준 FOV 변화량을 따로 보간해 더한다. ( KAN-1086 )
	float BlendedProfileFOV = 0.f;
	float BlendedAimFOVOffset = 0.f;
	USpringArmComponent* GetRangedAimCameraSpringArmComponent();
	USceneComponent* GetRangedAimCameraOffsetComponent();
	void RefreshCombatMoveSpeed();
	void UpdateFireAimPose(float DeltaTime);
	void UpdateStamina(float DeltaTime);
	void InitializeThrottleBarStamina(); // 머리 위 스로틀(스태미나) 바 소유자 연결 ( 260720 : 강성근 )

	// 복도/기본 카메라 프로파일 보간용 헬퍼 ( 조준 카메라 헬퍼와 동일한 동적 탐색 방식 )
	void CaptureCameraDefaults();
	UCameraComponent* GetFollowCameraComponent();

	UPROPERTY(ReplicatedUsing=OnRep_EquippedWeaponVisualState)
	FMetropiaEquippedWeaponVisualState EquippedWeaponVisualState;

	UFUNCTION()
	void OnRep_EquippedWeaponVisualState();

	UPROPERTY(ReplicatedUsing=OnRep_RangedAiming)
	bool bIsRangedAiming = false;

	UFUNCTION()
	void OnRep_RangedAiming();

	// 사격으로 진입한 조준 포즈. bIsRangedAiming과 달리 ABP 외의 어떤 부수효과에도 연결하지 않는다.
	// OnRep_은 두지 않는다 — 반응해야 할 부수효과가 없고 애님 인스턴스가 매 프레임 폴링한다.
	UPROPERTY(Replicated)
	bool bIsFireAimPose = false;

	// 매 틱 반동을 0으로 되돌린다.
	void UpdateSkyAimRecoil(float DeltaTime);

	// 하늘 사격 반동. 쏠 때마다 더해지고 매 틱 0으로 돌아온다.
	float SkyAimRecoilPitch = 0.f;
	float SkyAimRecoilYaw = 0.f;

	// 반동이 돌아오는 속도. 클수록 빨리 제자리로 온다.
	UPROPERTY(EditDefaultsOnly, Category="Combat|Aim", meta=(ClampMin="0.1"))
	float SkyAimRecoilRecoverySpeed = 9.f;

	// 스킬이 상체를 하늘로 돌리고 있는 동안 켜진다. 그 사이에는 총을 든 조준 자세를 쓴다.
	// 아이들 자세로 하늘을 보면 총이 내려가 있어 "쏘는 중"으로 안 보인다. ( KAN-720 )
	bool bIsSkyAimPose = false;

	// 저스트 회피로 얻은 짧은 무적. 참인 동안 모든 속성 변경(피해 포함)이 무시된다. ( KAN-724 )
	bool bJustDodgeInvulnerable = false;

	// 저스트 회피 무적 지속 시간(초). 게임 시간 기준이라 슬로우모션 연출(SlowMotionComponent) 동안은
	// 실제 시계로 더 오래 간다. 기본값 기준: 연출 0.35초 동안 게임 시간은 0.35 * 0.25 = 0.0875초만
	// 흐르고, 남은 0.45 - 0.0875 = 0.3625초가 연출이 끝난 뒤 정상 속도로 마저 흐른다. 그래서 설정값
	// 0.45초는 실제로는 0.35 + 0.3625 = 약 0.71초 동안 지속된다. 디자이너가 체감으로 값을 조정할 때
	// 참고할 실제 지속 시간이다.
	UPROPERTY(EditDefaultsOnly, Category="Combat|JustDodge", meta=(ClampMin="0.01"))
	float JustDodgeInvulnerableDuration = 0.45f;

	// 저스트 성공 시 돌려받는 스태미나 비율. 구르기 비용에 곱한다.
	UPROPERTY(EditDefaultsOnly, Category="Combat|JustDodge", meta=(ClampMin="0.0", ClampMax="1.0"))
	float JustDodgeStaminaRefundRatio = 0.6f;

	FTimerHandle JustDodgeInvulnerableTimerHandle;

	// 사격 감속 상태와 해제 타이머. ( KAN-794 )
	bool bIsFiringMoveSlowed = false;
	FTimerHandle FiringMoveSlowTimerHandle;

	// 남은 홀드 시간(초). 복제하지 않는다 — 권위와 예측 양쪽에서 각자 굴린다.
	float FireAimPoseRemainingSeconds = 0.f;

	// 마지막 사격 시각(월드 초). 음수면 아직 안 쐈다.
	double LastFireWorldSeconds = -1.0;

	// 사격 시점부터 조준 자세를 유지할 시간(초). 몽타주 길이(약 0.53초)를 포함한 총 유지 시간이며,
	// 기본값 1초는 몽타주가 끝난 뒤 약 0.47초를 더 유지한다. 0이면 사격 조준 포즈가 사실상 꺼진다.
	UPROPERTY(EditAnywhere, Category="Combat|Aim", meta=(ClampMin="0.0", UIMin="0.0"))
	float FireAimPoseHoldSeconds = 1.f;

	UPROPERTY(ReplicatedUsing=OnRep_CombatReloading)
	bool bIsCombatReloading = false;

	UFUNCTION()
	void OnRep_CombatReloading();

	UPROPERTY(ReplicatedUsing=OnRep_Running)
	bool bIsRunning = false;

	UFUNCTION()
	void OnRep_Running();

	bool bRunReentryLocked = false;
	float TimeSinceLastStaminaConsumption = 0.f;

	float CachedCombatBaseRunSpeed = 0.f;

	TWeakObjectPtr<USceneComponent> RangedAimCameraOffsetComponent;
	FVector RangedAimCameraOriginalRelativeLocation = FVector::ZeroVector;
	bool bHasRangedAimCameraOriginalRelativeLocation = false;

	// 직전 프레임에 TargetOffset에 더한 데드존 분. 조준 보간의 시작점에서 다시 빼야
	// 데드존이 조준 보간에 섞여 들어가지 않는다. ( 260918 : KAN-723 )
	FVector CachedDeadZoneOffset = FVector::ZeroVector;

	TWeakObjectPtr<USpringArmComponent> RangedAimCameraSpringArmComponent;
	FVector RangedAimCameraOriginalSpringArmTargetOffset = FVector::ZeroVector;
	bool bHasRangedAimCameraOriginalSpringArmTargetOffset = false;

	TWeakObjectPtr<UCameraComponent> FollowCameraComponent; // 현재 캐릭터를 따라다니는 카메라 
	
	void RefreshMapText();

	void SetPhysicsDelyTimer();

	// SetPhysicsDelyTimer가 대기하는 시간(초). BeginPlay에서 GravityScale을 0으로 낮춰두고,
	// 이 시간이 지나면 1.0으로 되돌린다(스폰 직후 위치가 확정되기 전에 중력으로 낙하가
	// 시작되는 것을 막기 위함).
	UPROPERTY(EditAnywhere, Category="Physics")
	float PhysicsDelaySeconds = 0.2f;

	UPROPERTY()
	FTimerHandle PhysicsDeleyTimer;

protected:
	// 변경 이벤트 발생 후 변경된 내용을 갱신 시킬 함수 
	void BindMoveSpeedAttribute();
	void OnMoveSpeedMultiplierChanged(const FOnAttributeChangeData& Data);
};
