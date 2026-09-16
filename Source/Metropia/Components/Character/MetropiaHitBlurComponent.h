#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaHitBlurComponent.generated.h"

class UMaterialParameterCollection;

/**
 * @brief 플레이어가 피격당했을 때 화면 블러(PP_HitBlur) 강도를 잠깐 올렸다가 감쇠시키는 컴포넌트
 * @details UMetropiaVisionVignetteComponent와 동일한 패턴: MPC 스칼라 파라미터를 C++에서 갱신하고
 *          실제 화면 효과는 포스트 프로세스 머티리얼이 그린다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaHitBlurComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaHitBlurComponent();

	// 에디터에서 만든 MPC_HitBlur 에셋을 여기에 할당한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitBlur")
	TObjectPtr<UMaterialParameterCollection> HitBlurMPC;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitBlur")
	FName IntensityParamName = "Intensity";

	// 블러가 최대 강도(1.0)에서 0으로 감쇠하는 데 걸리는 시간(초)
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitBlur", meta=(ClampMin="0.01"))
	float DecayDuration = 0.5f;

	// 피격 시 호출한다. 이미 감쇠 중이었어도 강도를 즉시 최대치(1.0)로 리셋한다.
	UFUNCTION(BlueprintCallable, Category="HitBlur")
	void TriggerHitBlur();

	// 경과 시간과 감쇠 지속시간만으로 강도를 계산하는 순수 함수. 월드 없이 테스트하기 위해 분리했다.
	static float ComputeDecayedIntensity(float ElapsedSinceTrigger, float DecayDuration);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float TimeSinceTrigger = 0.f;
};
