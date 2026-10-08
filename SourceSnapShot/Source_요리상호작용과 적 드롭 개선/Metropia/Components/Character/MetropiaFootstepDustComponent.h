#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MetropiaFootstepDustComponent.generated.h"

/**
 * @brief 캐릭터가 이동할 때 발밑에 만화풍 먼지 퍼프를 스폰하는 컴포넌트
 * @details 애니메이션 노티파이가 아니라 이동 거리 누적으로 판정한다. 손님 캐릭터에는
 *          AnimBlueprint가 없어 노티파이를 시퀀스마다 직접 배치해야 하는데, 이 방식은
 *          두 캐릭터 클래스에 부착만 하면 되고 애니메이션 에셋 수정이 필요 없다.
 *          대신 실제 발 접지 프레임과는 무관하다.
 */
UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaFootstepDustComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaFootstepDustComponent();

	virtual void TickComponent(
		float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	// 누적 거리가 보폭에 도달했는지 판정한다. 도달했으면 true를 반환하고 누적에서
	// 보폭만큼 차감한다(0으로 대입하지 않는다 — 그러면 프레임레이트에 따라 간격이 흔들린다).
	// 속도가 임계값 미만이면 누적을 0으로 리셋한다.
	static bool ShouldEmitPuff(
		float Speed,
		float DeltaTime,
		float SpeedThreshold,
		float DistancePerPuff,
		float& InOutAccumulatedDistance);

protected:
	// 이 속도(cm/s) 미만이면 퍼프를 내지 않는다. 손님의 MoveAnimationSpeedThreshold(3.f)보다
	// 넉넉히 높게 잡아, 걷기 애니메이션은 도는데 먼지만 안 나는 구간이 생기지 않게 한다.
	UPROPERTY(EditAnywhere, Category="Metropia|FootstepDust", meta=(ClampMin="0.0"))
	float SpeedThreshold = 20.f;

	// 이 거리(cm)를 이동할 때마다 퍼프 1회. 보폭에 맞춰 튜닝한다. 0 이하면 꺼진다.
	UPROPERTY(EditAnywhere, Category="Metropia|FootstepDust", meta=(ClampMin="0.0"))
	float DistancePerPuff = 90.f;

	// 비워두면 아무것도 스폰하지 않는다. 에셋 연결 전에도 안전하게 동작한다.
	UPROPERTY(EditAnywhere, Category="Metropia|FootstepDust", meta=(Categories="Niagara"))
	FGameplayTag DustNiagaraTag;

	UPROPERTY(EditAnywhere, Category="Metropia|FootstepDust")
	FVector DustScale = FVector(1.f);

	// 캡슐 밑단에서 아래로 쏘는 트레이스 길이(cm). 계단·경사에서 먼지가 공중에 뜨는 것을 막는다.
	UPROPERTY(EditAnywhere, Category="Metropia|FootstepDust", meta=(ClampMin="0.0"))
	float GroundTraceDistance = 40.f;

private:
	void SpawnPuff();

	// 캡슐 밑단에서 아래로 트레이스해 실제 바닥 위치를 구한다. 실패하면 캡슐 밑단을 쓴다.
	FVector ComputeFeetLocation() const;

	float AccumulatedDistance = 0.f;

	// 태그 매핑 누락 경고를 컴포넌트당 한 번만 남기기 위한 플래그.
	// 이 경로는 보폭마다 호출되므로 매번 로그를 남기면 출력 로그가 잠긴다.
	bool bWarnedMissingNiagaraEntry = false;
};
