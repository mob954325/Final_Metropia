/*
* [261103] 잔여 입자 대기 시도를 되돌리고 명중 위치에서 다음 프레임까지 표시 후 정리한다.
* [261103] 사용자 PIE 확인 후 유지 시간을 명중 이후 두 프레임으로 늘린다.
* [261103] RPG 연기를 위해 프레임 판정 대신 비행 종료 0.5초 후 정리한다.
* [261103] 충돌 표면과 Trail 종료 위치를 분리하고 마지막 구간을 비행 속도로 마무리한다.
* @date 2026-11-03
*/
/**
 * @class : 원거리 투사체인 AMetropiaProjectile 클래스. Base Class는 Actor
 * @authors : 이창진
 */

/*
* [260714] 사격 시점 치명타 존(구) 저장 필드와 판정 함수, 탄착 피격 이펙트 GameplayCue 실행 추가
* [260715] 치명타 탄착 시 데미지 배율(CriticalDamageMultiplier) 적용 추가. 배율은 어빌리티에서 주입
* [260715] 데미지 계산식(BaseDamage x CriticalDamageMultiplier)을 GE_Damage의 ExecutionCalculation으로 이전.
*          Projectile은 치명타 판정(위치 기반)만 하고 배율 값을 SetByCaller로 전달만 한다
* @date 2026-07-15
*/

#pragma once

#include "CoreMinimal.h"
#include "Metropia/MetropiaAbilityTypes.h"
#include "Metropia/UI/Battle/Damage/MetropiaDamageNumberSplit.h"
#include "GameFramework/Actor.h"
#include "MetropiaProjectile.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class USphereComponent;
class UProjectileMovementComponent;
class UMeshComponent;
struct FMetropiaShotDamageState;

UCLASS()
class METROPIA_API AMetropiaProjectile : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaProjectile();

	UPROPERTY(BlueprintReadWrite, meta = (ExposeOnSpawn = true))
	FDamageEffectParams DamageEffectParams;

	// 사격 시점에 저장된 치명타 판정 구(크로스헤어 사격범위)의 중심. 어빌리티가 스폰 시 주입한다.
	UPROPERTY(BlueprintReadWrite, meta = (ExposeOnSpawn = true))
	FVector CritZoneCenter = FVector::ZeroVector;

	// 치명타 판정 구 반지름(cm). 0 이하면 치명타 판정 없음.
	UPROPERTY(BlueprintReadWrite, meta = (ExposeOnSpawn = true))
	float CritZoneRadius = 0.f;

	// 치명타 판정 시 BaseDamage에 곱할 배율. 어빌리티가 스폰 시 주입한다. (주입 없으면 기본 1.5 폴백)
	UPROPERTY(BlueprintReadWrite, meta = (ExposeOnSpawn = true))
	float CriticalDamageMultiplier = 1.5f;

	// 맞힌 데미지 숫자를 나눠 보여 주는 설정. 어빌리티가 스폰 시 주입하고 데미지 UI가 읽는다. ( 261021 : KAN-1025 )
	UPROPERTY(BlueprintReadOnly, Transient)
	FMetropiaDamageNumberSplit DamageNumberSplit;

	TSharedPtr<FMetropiaShotDamageState> ShotDamageState;

	// 탄착점이 치명타 존(구) 안인지 판정한다. 반지름 0 이하는 항상 false.
	static bool IsInsideCritZone(const FVector& Center, float Radius, const FVector& ImpactPoint);

	/**
	 * 발사 직후 가속 구간의 현재 속도를 구한다. ( 260911 )
	 *
	 * 순항 속도 그대로 쏘면 탄이 한 프레임에 1m 넘게 건너뛰어, 총구 근처에서는 한 번도
	 * 그려지지 않는다. 그래서 발사 순간만 느리게 시작해 순항 속도까지 끌어올린다.
	 * 탄이 총구를 떠나는 모습과 뻗어나가는 모습이 둘 다 보이게 하려는 연출이다.
	 *
	 * 속도 = 순항 x (비율 + (1 - 비율) x (경과/지속)^지수)
	 *
	 * @param CruiseSpeed  최종 순항 속도(cm/s)
	 * @param SpeedFraction 시작 속도 비율(0~1). 1 이상이면 가속 없이 처음부터 순항이다.
	 * @param Duration     순항 속도에 도달하기까지 걸리는 시간(초). 0 이하면 가속 없음.
	 * @param Exponent     1이면 등가속, 클수록 초반을 더 오래 느리게 끈다.
	 * @param Elapsed      발사 후 경과 시간(초)
	 */
	static float CalculateLaunchSpeed(
		float CruiseSpeed, float SpeedFraction, float Duration, float Exponent, float Elapsed);

	UPROPERTY()
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent;
	
	void SpawnEffect(const FVector& Location, const FRotator& Rotation) const;
	
protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool IsValidOverlap(AActor* OtherActor) const;

	// 비행이 끝난 투사체는 액터 겹침 알림(BP의 ActorBeginOverlap)을 받지 않는다. 예전에는 파괴돼서 받지 않았다.
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	TObjectPtr<USphereComponent> SphereComponent;

	// 이펙트 남기기 용도로 풀링 대기시간을 설정할수 있다.
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float PullingWaitSeconds = 0.5f;
	
public:
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 벽에 안 맞고 빗나간 탄이 날아가는 최대 시간(초). ( 261020 : 10 -> 5 )
	// 빗나간 탄도 트레이서·이동·틱을 계속 돌리기 때문에, 연사하면 화면 밖에서 수십 개가 쌓였다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float LifeSpan = 5.0f;

	// ---- 풀 재사용 ( 261020 ) ----------------------------------------------
	// UMetropiaProjectilePoolSubsystem만 부른다. 풀을 거치지 않은 투사체는 예전처럼 파괴된다.

	// 풀에서 만든 투사체로 표시한다. 비행이 끝나면 파괴 대신 풀로 돌아간다.
	void MarkPooled() { bPooled = true; }

	// 쉬던 투사체를 다음 발사 자리로 옮기고, 어빌리티가 주입하던 값을 클래스 기본값으로 되돌린다.
	void PrepareForReuse(const FTransform& SpawnTransform, AActor* InOwner, APawn* InInstigator);

	// 발사 준비. 처음 만들 때는 BeginPlay가, 재사용 때는 풀이 부른다.
	void StartFlight(bool bReused);

	bool IsInFlight() const { return bInFlight; }
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag hitNiagaraTag;

	// ---- 무기별 이펙트 ( 261001 ) ------------------------------------------
	// 사격 어빌리티가 스폰할 때 넣는다. 여러 무기가 같은 투사체 BP를 써도 무기마다 이펙트를 다르게 하려는 것이다.
	// 비어 있으면 BP에 들어 있는 나이아가라 / hitNiagaraTag를 그대로 쓴다.
	// 클라이언트의 투사체 복사본도 BeginPlay에서 트레이서를 갈아 끼워야 하므로 복제한다.

	// 트레이서로 쓸 나이아가라. BP의 첫 번째 나이아가라 컴포넌트를 이것으로 바꾼다.
	UPROPERTY(Replicated, BlueprintReadWrite, Category="Projectile|Effects", meta=(ExposeOnSpawn = true))
	TObjectPtr<UNiagaraSystem> TracerEffectOverride;

	// 탄착 이펙트. 있으면 hitNiagaraTag 대신 이것을 재생한다.
	UPROPERTY(Replicated, BlueprintReadWrite, Category="Projectile|Effects", meta=(ExposeOnSpawn = true))
	TObjectPtr<UNiagaraSystem> HitEffectOverride;

	UPROPERTY(Replicated, BlueprintReadWrite, Category="Projectile|Effects", meta=(ExposeOnSpawn = true))
	FVector HitEffectScale = FVector(1.0f);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 맞은 적을 공중으로 띄울지. RPG처럼 터지는 탄만 BP에서 켠다. 폭발 범위에 휘말린 적도 같이 뜬다. ( 260929 : KAN-799 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|KnockBack")
	FMetropiaAirKnockBack AirKnockBack;

	// ---- 폭발 범위 피해 ( 260922 : KAN-741 ) ------------------------------
	// RPG처럼 "부딪치면 터지고 그 범위 안의 적이 전부 맞는" 무기를 위한 것이다.
	// 기본값 0이면 지금까지처럼 직격한 대상 하나만 맞는다. 기존 무기는 전부 0이라 동작이 안 바뀐다.

	// 폭발 반경(cm). 0 이하면 범위 피해 없음.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Explosion", meta=(ClampMin="0"))
	float ExplosionRadius = 0.f;

	/**
	 * 중심에서 멀어질수록 데미지가 줄어드는 정도(0~1).
	 * 0이면 반경 안 어디서든 전부 같은 데미지, 1이면 가장자리에서 0이 된다.
	 * 직격 대상은 거리 0으로 쳐서 항상 최대 데미지를 받는다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Explosion",
		meta=(ClampMin="0", ClampMax="1", EditCondition="ExplosionRadius > 0"))
	float ExplosionDamageFalloff = 0.f;

	/**
	 * 거리에 따른 데미지 배율을 구하는 순수 함수. 월드 없이 테스트하려고 분리했다.
	 *
	 * @param Distance 폭발 중심에서 대상까지의 거리(cm)
	 * @param Radius   폭발 반경(cm). 0 이하면 범위 피해가 없다는 뜻이라 0을 돌려준다.
	 * @param Falloff  감쇠 정도(0~1)
	 * @return         0~1 배율. 반경 밖이면 0.
	 */
	static float ComputeExplosionDamageScale(float Distance, float Radius, float Falloff);

	// ---- 벽 관통 방지 ( 260911 : KAN-658 ) -------------------------------
	// 탄이 한 프레임에 몇 미터를 건너뛰기 때문에, 매 프레임 현재 위치만 보는 겹침 판정으로는
	// 그 사이에 있던 벽을 통째로 지나칠 수 있다. 그래서 발사 시점에 한 번만 앞을 훑어
	// "어디서 막히는가"를 기억해 두고, 그 지점을 지나면 멈춘다.
	//
	// 매 틱 충돌 질의를 하지 않으므로 싸고, 총구가 총·몸에 파묻혀 시작하는 문제도
	// 발사 시점 한 번만 다루면 된다.

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Blocking")
	bool bStopAtBlockingGeometry = true;

	// 발사 시점에 앞을 살펴볼 거리(cm). 이보다 먼 벽은 보지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Blocking",
		meta=(ClampMin="100", EditCondition="bStopAtBlockingGeometry"))
	float BlockingTraceRange = 20000.f;

	// ---- 발사 가속 연출 ( 260911 ) --------------------------------------
	// 순항 속도가 빠를수록 탄이 한 프레임에 건너뛰는 거리가 커져서, 총구 근처에서는
	// 한 번도 그려지지 않는다. 발사 순간만 느리게 시작하면 그 구간이 눈에 들어온다.
	// 탄속 자체(기획 수치)는 건드리지 않고 처음 몇 프레임의 분포만 바꾸는 방식이다.

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Launch")
	bool bUseLaunchAcceleration = true;

	// 트레이서(나이아가라) 재생 배속. 1보다 크면 꼬리 입자가 그만큼 빨리 사라진다. ( KAN-787 )
	// 마우스를 쓸며 쏠 때 이전 방향으로 날아가는 탄의 꼬리가 오래 남아 "한 박자 늦게 쏜다"로 보였다.
	// 에셋 원본은 그대로 두고 투사체별로 줄인다(미니건만 올림).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Launch", meta=(ClampMin="0.1", ClampMax="10.0"))
	float TrailTimeDilation = 1.0f;

	// 켜면 스폰 순간(아직 총구 위치) 트레이서를 한 틱 미리 돌려 첫 점을 총구에 찍는다. ( KAN-787 )
	// 트레이서는 생성 후 1~2프레임 아무것도 안 그려, 끄면 총구와 불꽃 줄기 사이가 비어 보인다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Launch")
	bool bStartTrailAtMuzzle = true;

	// 발사 순간 속도 = 순항 속도 x 이 비율. 작을수록 총구 앞에서 더 또렷하게 보인다.
	// 0.08이면 순항 9000cm/s 기준 첫 프레임에 약 13cm 이동한다(54fps).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Launch",
		meta=(ClampMin="0.01", ClampMax="1.0", EditCondition="bUseLaunchAcceleration"))
	float LaunchSpeedFraction = 0.08f;

	// 순항 속도에 도달하기까지 걸리는 시간(초). 길수록 가속이 잘 보이지만 탄착이 늦어진다.
	// 0.07초면 54fps에서 4프레임이고, 등속으로 쐈을 때보다 약 43ms 늦게 도달한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Launch",
		meta=(ClampMin="0.0", ClampMax="0.5", EditCondition="bUseLaunchAcceleration"))
	float LaunchAccelerationDuration = 0.07f;

	// 가속 곡선. 1이면 등가속, 클수록 초반을 더 오래 느리게 끌다가 확 빨라진다.
	// 기본값 조합에서 프레임별 이동 거리는 13 / 24 / 56 / 110 / 167cm 로 벌어진다.
	// 첫 두 프레임이 총구에 붙어 있어 "총에서 나왔다"가 보이고, 그 뒤로 확 뻗는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|Launch",
		meta=(ClampMin="0.1", ClampMax="4.0", EditCondition="bUseLaunchAcceleration"))
	float LaunchAccelerationExponent = 2.0f;

private:
	// 발사 가속에 쓰는 상태.
	void BeginLaunchAcceleration();
	void UpdateLaunchAcceleration(float DeltaTime);

	/**
	 * 발사 시점에 한 번만 앞을 훑어 막히는 지점을 기억한다. ( 260911 : KAN-658 )
	 *
	 * ECC_Projectile 채널로 단일 라인 트레이스를 쏜다. 이 프로젝트에서 벽(BlockObjects)은
	 * 이 채널을 Block하고 폰은 Overlap하므로, 단일 트레이스에는 **벽만** 잡힌다.
	 * 적 명중은 기존 겹침 판정이 그대로 담당한다.
	 */
	void CacheBlockingHit();

	/** 기억해 둔 벽 지점을 지났는지. */
	bool HasReachedBlockingPoint() const;

	/** 겹침과 벽 판정이 공유하는 충돌 처리. 데미지/이펙트/큐를 실행하고 투사체를 파괴한다. */
	void HandleProjectileHit(AActor* HitActor, const FVector& ImpactPoint, const FVector& ImpactNormal, const FVector& ProjectileCenter);

	/**
	 * 폭발 반경 안의 대상에게 데미지를 준다. ExplosionRadius가 0 이하면 아무것도 하지 않는다.
	 * 직격 대상(DirectHitActor)은 이미 맞았으므로 건너뛴다.
	 */
	void ApplyExplosionDamage(const FVector& Origin, AActor* DirectHitActor);

	/** 한 대상에게 데미지 스펙을 적용한다. 직격과 폭발이 공유한다. */
	void ApplyDamageTo(AActor* TargetActor, float DamageScale, float CriticalMultiplier);

	/** 비행 종료 시 위치를 고정하고 0.5초 동안 표시한 뒤 정리한다. */
	void FinishFlight();

	/** 표면 접촉점 대신 직선 궤적상의 투사체 중심에서 비행을 끝낸다. */
	void FinishFlightAtImpact(const FVector& ProjectileCenter);

	/** 마지막 이동 시간을 반영한 뒤 탄두만 종료하고 기존 리본·연기는 계속 갱신한다. */
	void EndTracerAtImpact(float FlightSpeed);

	/** 비행 종료 0.5초 후 풀 반환 또는 파괴한다. */
	void ReturnToPool();

	/** 가속 중이거나 확인할 벽 지점이 있을 때만 틱이 필요하다. 아니면 끈다. */
	void UpdateTickNeed();

	bool bPooled = false;
	bool bInFlight = false;
	FTimerHandle LifeSpanTimerHandle;
	FTimerHandle PoolReturnTimerHandle;
	TArray<TWeakObjectPtr<UMeshComponent>> ImpactHiddenMeshes;

	// 재사용 때 되돌릴 트레이서 원본(BP의 첫 나이아가라 컴포넌트 애셋).
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> DefaultTracerAsset;

	// 재사용 때 다시 켤 트레이서들(BP에서 자동 활성으로 둔 것만).
	TArray<TWeakObjectPtr<UNiagaraComponent>> AutoActivateTrailComponents;

	float CruiseSpeed = 0.f;
	float LaunchElapsedSeconds = 0.f;
	bool bLaunchAccelerating = false;

	// 발사 지점과, 앞에서 막히는 지점. 거리 비교만으로 도달 여부를 판정한다.
	FVector LaunchLocation = FVector::ZeroVector;
	FVector BlockingLocation = FVector::ZeroVector;
	FVector BlockingNormal = FVector::ZeroVector;
	TWeakObjectPtr<AActor> BlockingActor;
	float BlockingDistanceSquared = 0.f;
	bool bHasBlockingHit = false;
};
