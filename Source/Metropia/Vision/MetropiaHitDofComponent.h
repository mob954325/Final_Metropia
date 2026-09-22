#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaHitDofComponent.generated.h"

class UMaterialParameterCollection;
class USpringArmComponent;

/**
 * @brief 피격 스택이 쌓일수록 화면의 초점이 흐려지는 연출 컴포넌트 (KAN-710).
 * @details UMetropiaHitVignetteComponent / UMetropiaHitBlurComponent와 같은 패턴이다.
 *          값 관리는 이 컴포넌트가 하고, 실제 화면은 MPC_HitDof를 읽는 PP_HitDof가 그린다.
 *
 *          형제들과 다른 점이 둘 있다.
 *
 *          1. 한 방에 최대치로 튀었다가 감쇠하는 펄스가 아니라, 맞을 때마다 한 칸씩 쌓이고
 *             안 맞으면 한 칸씩 빠지는 스택이다. 그래서 상태가 시간 하나가 아니라
 *             (마지막 피격 시점의 스택, 그 뒤 지난 시간) 두 개다.
 *          2. 플레이어가 맞았을 때만 반응한다. AMetropiaCharacter::OnHit은 적이 맞아도
 *             실행되는데 MPC는 전역이라, 가드가 없으면 적이 맞을 때 플레이어 화면이 흐려진다.
 *
 *          포스트 프로세스는 UMG 합성 전에 끝나므로 HUD는 흐려지지 않는다(KAN-710 댓글 문의).
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaHitDofComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaHitDofComponent();

	// 에디터에서 만든 MPC_HitDof 에셋을 여기에 할당한다. 비어 있으면 아무 일도 하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitDof")
	TObjectPtr<UMaterialParameterCollection> HitDofMPC;

	// 흐림 정도(0~1). PP_HitDof가 이 값에 블러 반경을 곱한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitDof")
	FName IntensityParamName = "DofIntensity";

	// 초점이 맞는 거리(cm). bTrackCameraFocusDistance가 켜져 있을 때만 이 컴포넌트가 덮어쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitDof")
	FName FocusDistanceParamName = "FocusDistance";

	// 이만큼 쌓이면 최대로 흐려진다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitDof", meta=(ClampMin="1"))
	int32 MaxStacks = 5;

	/**
	 * 맞지 않고 이만큼 버티면 회복이 시작된다(초).
	 * 짧게 잡을수록 한 대 맞고 바로 선명해진다. 0이면 맞는 즉시 걷히기 시작한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitDof|Recovery", meta=(ClampMin="0.0"))
	float RecoveryDelay = 0.8f;

	/**
	 * 회복이 시작된 뒤 한 스택씩 빠지는 간격(초). 회복 속도를 정하는 값이다.
	 * 가득 찬 상태에서 완전히 선명해지기까지 걸리는 시간은
	 *   RecoveryDelay + RecoveryInterval * (MaxStacks - 1)
	 * 이다. 기본값(0.8 + 0.25 * 4)이면 약 1.8초다. 더 빠르게 하려면 이 값을 줄인다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitDof|Recovery", meta=(ClampMin="0.01"))
	float RecoveryInterval = 0.25f;

	/**
	 * 화면이 목표 흐림에 따라붙는 속도. 클수록 즉각적이고, 작을수록 뭉근하게 변한다.
	 * 이게 없으면 스택이 바뀔 때마다 흐림이 계단처럼 튄다. 회복이 빨라질수록 이 값도
	 * 같이 올려야 스택은 빠졌는데 화면만 늦게 맑아지는 어긋남이 안 생긴다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitDof|Recovery", meta=(ClampMin="0.0"))
	float BlendSpeed = 12.0f;

	/**
	 * 초점 거리를 스프링암 길이에 맞춰 따라가게 한다.
	 * 조준하면 카메라 프로파일이 암 길이를 바꾸는데, 초점이 고정이면 그때 캐릭터가 흐려진다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitDof")
	bool bTrackCameraFocusDistance = true;

	// 피격 시 호출한다. 스택을 한 칸 올리고 회복 타이머를 처음부터 다시 센다.
	UFUNCTION(BlueprintCallable, Category="HitDof")
	void AddHitStack();

	// 스택을 즉시 전부 없앤다. 리스폰이나 컷신처럼 연출을 끊어야 할 때 쓴다.
	UFUNCTION(BlueprintCallable, Category="HitDof")
	void ClearHitStacks();

	// 지금 화면에 반영되고 있는 흐림 정도(0~1). 디버그와 테스트용.
	UFUNCTION(BlueprintPure, Category="HitDof")
	float GetDisplayedIntensity() const { return DisplayedIntensity; }

	/**
	 * 마지막 피격 이후 지난 시간으로 남은 스택을 구한다.
	 *
	 * RecoveryDelay가 지난 순간 첫 스택이 빠지고, 그 뒤로 RecoveryInterval마다 한 칸씩 빠진다.
	 * 예) Delay 3초 / Interval 1.5초면 3.0초에 1개, 4.5초에 2개, 6.0초에 3개가 빠져 있다.
	 */
	static int32 ComputeRemainingStacks(int32 StacksAtLastHit, float TimeSinceLastHit,
		float RecoveryDelay, float RecoveryInterval);

	// 스택 수를 0~1 강도로 바꾼다. MaxStacks를 넘겨도 1을 넘지 않는다.
	static float StacksToIntensity(int32 Stacks, int32 MaxStacks);

	// Current를 Target 쪽으로 한 프레임만큼 당긴다. 절대 Target을 지나치지 않는다.
	static float BlendTowards(float Current, float Target, float BlendSpeed, float DeltaTime);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	// 소유자가 플레이어가 조종하는 폰인가. MPC가 전역이라 적의 피격에 반응하면 안 된다.
	bool IsOwnedByPlayer() const;

	// 초점 거리로 쓸 스프링암 길이. 스프링암이 없으면 음수를 돌려주고 호출부가 건너뛴다.
	float GetCameraFocusDistance();

	// 마지막으로 맞은 순간의 스택 수. 그 뒤로는 시간으로 깎아 쓴다.
	int32 StacksAtLastHit = 0;

	float TimeSinceLastHit = 0.f;

	// 실제로 MPC에 쓰고 있는 값. 목표 강도를 향해 부드럽게 따라간다.
	float DisplayedIntensity = 0.f;

	TWeakObjectPtr<USpringArmComponent> CachedSpringArm;
};
