#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Metropia/MetropiaAbilityTypes.h"
#include "MetropiaBulletRainField.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

/**
 * @brief 일정 시간 동안 원형 범위에 탄막을 뿌리고 주기적으로 피해를 주는 연출 액터. ( KAN-720 )
 * @authors : 이창진
 *
 * @details 어빌리티가 아니라 액터인 이유가 있다. 이미 하늘로 쏜 총알은 그 뒤 시전자가 맞아
 *          쓰러지든 구르든 떨어져야 한다. 수명을 어빌리티와 분리해야 그게 성립한다.
 *          AMetropiaProjectile이 FDamageEffectParams를 받아 스스로 적용하는 것과 같은 패턴이다.
 */
UCLASS()
class METROPIA_API AMetropiaBulletRainField : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaBulletRainField();

	/**
	 * 지속시간 동안 몇 번 피해를 줄지 센다.
	 * 간격이 0 이하면 0을 돌려준다. 0으로 나누면 무한이 되기 때문이다.
	 */
	static int32 ComputeDamageTickCount(float Duration, float Interval);

	/**
	 * 대상이 원 안에 있는지. 높이를 빼고 수평 거리만 본다.
	 * 아이소메트릭이라 적과 바닥의 Z가 제각각인데, 3차원 거리로 재면 언덕 위의 적이
	 * 원 안에 서 있는데도 빠진다.
	 */
	static bool IsInsideTargetRadius(const FVector& Center, const FVector& Target, float Radius);

	/**
	 * 탄착 하나를 찍을 간격(초). 초당 개수가 0 이하면 0을 돌려준다(연출 없음).
	 */
	static float ComputeImpactInterval(int32 ImpactsPerSecond);

	/**
	 * 원 안의 임의의 한 점(중심 기준 오프셋).
	 *
	 * 반지름에 난수를 그냥 곱하면 가운데에 몰린다. 면적이 반지름의 제곱에 비례하기 때문이다.
	 * 제곱근을 씌워야 원 전체에 고르게 흩어진다.
	 */
	static FVector2D RandomPointInCircle(FRandomStream& Stream, float Radius);

	/**
	 * 탄막을 시작한다. 어빌리티가 스폰 직후 한 번 부른다.
	 * 값을 생성자가 아니라 여기서 받는 이유는, 어빌리티가 정한 수치를 그대로 쓰기 위해서다.
	 */
	UFUNCTION(BlueprintCallable, Category="BulletRain")
	void Activate(const FDamageEffectParams& InDamageEffectParams, float InRadius, float InDuration, float InDamageInterval);

	/**
	 * 탄막 나이아가라의 태그. 실제 애셋은 나이아가라 데이터애셋이 이 태그로 물고 있다.
	 *
	 * 시스템을 직접 참조하지 않는 이유는 이 프로젝트가 VFX를 전부 태그로 다루기 때문이다
	 * (Niagara.Roll.BodyTrail 등). 그래야 아트가 애셋을 갈아끼워도 코드가 안 바뀐다.
	 * 등록이 안 돼 있으면 연출만 안 나오고 피해는 그대로 들어간다.
	 */
	UPROPERTY(EditDefaultsOnly, Category="BulletRain", meta=(Categories="Niagara"))
	FGameplayTag RainNiagaraTag;

	/**
	 * 바닥에 꽂히는 탄착 연출. 한 발마다 하나씩 원 안 아무 자리에 스폰한다.
	 *
	 * 태그 레지스트리를 쓰지 않고 애셋을 직접 무는 이유가 있다. 레지스트리 행은
	 * EditDefaultsOnly 구조체라 스크립트로 추가할 수 없어 사람이 손으로 넣어야 하는데,
	 * 이 스킬에서 그 수동 단계가 이미 두 번 어긋났다. ( KAN-720 QA )
	 * 여기 직접 물려두면 배선이 스크립트로 끝나고 빠지는 일이 없다.
	 */
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|FX")
	TObjectPtr<UNiagaraSystem> ImpactEffect = nullptr;

	// 탄착 연출 크기 배수. 팩 기본 크기가 바닥 탄착치고 작아서 키워 둔다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|FX", meta=(ClampMin="0.1"))
	float ImpactScale = 2.0f;

	// 초당 탄착 개수. 피해 주기와 무관하다. 연출 밀도만 정한다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|FX", meta=(ClampMin="1", ClampMax="60"))
	int32 ImpactsPerSecond = 14;

	// 탄착 자리를 찾을 때 위에서 아래로 훑는 높이(cm). 경사와 계단을 따라가게 한다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|FX", meta=(ClampMin="100.0"))
	float GroundTraceHeight = 1200.f;

private:
	// 한 주기마다 불린다. 범위 안의 대상에게 피해를 주고, 남은 횟수가 없으면 스스로 사라진다.
	void ApplyDamageTick();

	// 탄착 타이머를 건다. 연출용 애셋이 없으면 아무 일도 하지 않는다.
	void StartImpactEffects(float InDuration);

	// 탄착 하나를 원 안 임의의 자리에 찍는다. 피해와 별개로 훨씬 촘촘하게 돈다.
	void SpawnImpactTick();

	// (X, Y)에서 바닥 높이를 찾는다. 못 찾으면 이 액터의 높이를 쓴다.
	FVector FindGroundLocation(const FVector2D& Offset) const;

	// 범위 안에서 피해를 받을 대상을 모은다. AMetropiaProjectile::IsValidOverlap과 같은 규칙이다.
	void CollectTargets(TArray<AActor*>& OutTargets) const;

	FDamageEffectParams DamageEffectParams;

	float Radius = 0.f;

	// 남은 피해 횟수. 0이 되면 액터를 파괴한다.
	int32 RemainingDamageTicks = 0;

	FTimerHandle DamageTimerHandle;
	FTimerHandle ImpactTimerHandle;

	// 이번 발동에서 실제로 몇 발을 찍었는지. 진단 로그에만 쓴다.
	int32 SpawnedImpactCount = 0;

	// 탄착 자리를 뽑는 난수. 스폰마다 새 스트림을 만들면 같은 자리만 나온다.
	FRandomStream ImpactStream;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> RainComponent = nullptr;
};
