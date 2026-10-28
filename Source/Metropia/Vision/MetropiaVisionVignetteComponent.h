/*
* [261026] 열차 탑승/하차 연출용 시야각 반각 런타임 덮어쓰기 추가 (블렌드, 화면 비네트와 적 가시성 게이팅이 같은 유효값을 읽음)
* @date 2026-10-26
*/
/*
* [260929] 사망 터널비전용 MPC_Vision.Radius 런타임 덮어쓰기 추가 (해제 시 이전 값 복원)
* [260929] 사망 터널비전용 MPC_Vision.InnerRadius 런타임 덮어쓰기 추가
* @date 2026-09-29
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaVisionVignetteComponent.generated.h"

class UMaterialParameterCollection;

/**
 * @brief 플레이어 위치를 MPC_Vision에 매 틱 반영해 화면 비네트 포스트 프로세스가 따라오게 하는 초경량 컴포넌트.
 * @details 실제 벽 차폐 계산은 하지 않는다. 순수 거리 기반 연출용.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaVisionVignetteComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaVisionVignetteComponent();

	// 에디터에서 만든 MPC_Vision 에셋을 여기에 할당한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	TObjectPtr<UMaterialParameterCollection> VisionMPC;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	FName PlayerLocationParamName = "PlayerLocation";

	// MPC_Vision에서 플레이어가 바라보는 방향(GetActorForwardVector())을 받을 Vector 파라미터 이름.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	FName PlayerForwardParamName = "PlayerForward";

	// 시야각 반각(도, 총 시야각은 이 값의 2배)의 단일 소스. 화면 비네트(MPC_Vision.FOVHalfAngleDegrees)와
	// UMetropiaVisibilityGatedComponent(적 가시성 게이팅)가 둘 다 이 값을 읽어서 항상 일치시킨다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision", meta=(ClampMin="0", ClampMax="180"))
	float FieldOfViewHalfAngleDegrees = 60.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	FName FieldOfViewHalfAngleDegreesParamName = "FOVHalfAngleDegrees";

	// 이 반경(XY 평면 기준) 안이면 각도와 무관하게 항상 시야각 안으로 취급하는 근접 반경의 단일 소스.
	// 화면 비네트(MPC_Vision.InnerRadius)와 UMetropiaVisibilityGatedComponent가 둘 다 이 값을 읽는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision", meta=(ClampMin="0"))
	float CloseRangeAlwaysVisibleRadius = 150.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	FName CloseRangeAlwaysVisibleRadiusParamName = "InnerRadius";

	// 거리 비네트 반경. 평소에는 쓰지 않고 MPC_Vision 에셋 값을 그대로 쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	FName RadiusParamName = "Radius";

	// 부채꼴(시야 원뿔)의 꼭지점을 캐릭터 정면 축으로 얼마나 옮길지. 음수면 캐릭터 뒤쪽이다.
	// 꼭지점이 캐릭터 발밑에서 시작하면 근거리 좌우가 부채꼴 밖으로 빠지므로, 뒤로 물려 좌우를
	// 넓히는 밸런싱 손잡이다. 화면 비네트(MPC_Vision.ConeApex)와 UMetropiaVisibilityGatedComponent의
	// 각도 판정이 둘 다 이 값을 단일 소스로 읽는다.
	// 거리 판정과 LOS 트레이스 시작점은 이 값에 영향받지 않는다 - 뒤로 밀린 지점에서 트레이스를
	// 시작하면 캐릭터 뒤 벽에 막혀 적이 사라진다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	float ConeApexForwardOffset = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	FName ConeApexParamName = "ConeApex";

	// 각도 판정에 쓸 꼭지점의 월드 위치. 소유 액터가 없으면 ZeroVector.
	UFUNCTION(BlueprintPure, Category="Vision")
	FVector GetConeApexLocation() const;

	// 월드 없이 자동화 테스트에서 검증하기 위해 분리한 순수 계산부.
	static FVector ComputeConeApexLocation(const FVector& OwnerLocation, const FVector& OwnerForward, float ForwardOffset);

	// VisionMPC가 그 이름의 벡터 파라미터를 실제로 선언하고 있는지 확인한다.
	// MPC_Vision에 ConeApex를 추가하기 전까지 매 틱 경고가 찍히는 것을 막는다.
	static bool HasVectorParameter(const UMaterialParameterCollection* InVisionMPC, FName ParameterName);

	// VisionMPC가 유효한지만 판단하는 순수 함수. 월드 없이 자동화 테스트에서 검증하기 위해 분리했다.
	static bool ShouldUpdateVisionMPC(const UMaterialParameterCollection* InVisionMPC);

	// 화면 비네트(MPC_Vision.InnerRadius)만 덮어쓴다. 가시성 게이팅이 읽는 CloseRangeAlwaysVisibleRadius는 그대로 둔다.
	void SetInnerRadiusOverride(float InInnerRadius);
	void ClearInnerRadiusOverride();

	// 현재 MPC_Vision.Radius 값. VisionMPC가 없으면 0.
	float GetRadius() const;

	// 덮어쓰는 동안 매 틱 MPC_Vision.Radius에 쓰고, 해제하면 덮어쓰기 전 값으로 되돌린다.
	void SetRadiusOverride(float InRadius);
	void ClearRadiusOverride();

	// 시야각 반각을 InHalfAngleDegrees로 BlendTime초 동안 보간해 덮어쓴다. (180이면 부채꼴이 없어진다. 0 이하 BlendTime은 즉시)
	// 화면 비네트(MPC_Vision.FOVHalfAngleDegrees)와 UMetropiaVisibilityGatedComponent가 둘 다 GetEffectiveFieldOfViewHalfAngleDegrees를 읽는다.
	void SetFieldOfViewOverride(float InHalfAngleDegrees, float BlendTime);

	// 덮어쓰기를 풀고 FieldOfViewHalfAngleDegrees(기본값)로 BlendTime초 동안 보간해 돌아간다.
	void ClearFieldOfViewOverride(float BlendTime);

	bool HasFieldOfViewOverride() const { return FieldOfViewOverride.IsSet(); }

	// 지금 화면 비네트와 가시성 게이팅이 쓰는 시야각 반각. 덮어쓰기/보간 중이 아니면 FieldOfViewHalfAngleDegrees와 같다.
	UFUNCTION(BlueprintPure, Category="Vision")
	float GetEffectiveFieldOfViewHalfAngleDegrees() const;

	// 월드 없이 자동화 테스트에서 검증하기 위해 분리한 순수 계산부. Speed가 0 이하면 Target으로 즉시 간다.
	static float ComputeBlendedFieldOfView(float Current, float Target, float DegreesPerSecond, float DeltaTime);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	TOptional<float> InnerRadiusOverride;
	TOptional<float> RadiusOverride;
	float RadiusBeforeOverride = 0.f;

	// 시야각 덮어쓰기 목표값. 비어 있으면 FieldOfViewHalfAngleDegrees를 목표로 한다.
	TOptional<float> FieldOfViewOverride;

	// 보간 중인 현재 유효값. 음수면 아직 한 번도 갱신되지 않아 FieldOfViewHalfAngleDegrees를 그대로 쓴다.
	float EffectiveFieldOfViewHalfAngle = -1.f;

	// 보간 속도(도/초). 0 이하면 목표로 즉시 따라간다.
	float FieldOfViewBlendSpeed = 0.f;
};
