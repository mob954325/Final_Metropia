#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaHitVignetteComponent.generated.h"

class UMaterialParameterCollection;

/**
 * @brief 피격 시 화면 가장자리에 빨간 비네트를 순간적으로 재생하는 이벤트 트리거형 컴포넌트.
 * @details UMetropiaVisionVignetteComponent(시야각 비네트, 매틱 상시 갱신)와는 목적이 달라
 *			별도의 MPC/포스트 프로세스 재질을 쓴다. 평소에는 틱이 꺼져 있고, TriggerHitFlash()가
 *			호출된 순간부터 펄스가 끝날 때까지만 틱이 켜진다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaHitVignetteComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaHitVignetteComponent();

	// 에디터에서 만든 MPC_HitVignette 에셋을 여기에 할당한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitVignette")
	TObjectPtr<UMaterialParameterCollection> HitVignetteMPC;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitVignette")
	FName IntensityParamName = "HitFlashIntensity";

	// 펄스 전체 길이(초). 이 시간에 걸쳐 강도가 1.0 -> 0.0으로 감쇠한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitVignette", meta=(ClampMin="0.01"))
	float PulseDuration = 0.6f;

	// 맞을 때마다 호출한다. 진행 중인 펄스가 있어도 강도를 1.0부터 다시 시작한다.
	// HitVignetteMPC가 비어있으면 조용히 아무 일도 하지 않는다.
	UFUNCTION(BlueprintCallable, Category="HitVignette")
	void TriggerHitFlash();

	// 경과시간에 따른 강도(1.0 -> 0.0, 선형 감쇠)를 계산하는 순수 함수. 월드 없이 테스트 가능.
	static float ComputeHitFlashIntensity(float ElapsedTime, float PulseDuration);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float ElapsedSincePulseStart = 0.f;
	bool bPulseActive = false;
};
