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
#include "GameFramework/Actor.h"
#include "MetropiaProjectile.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class USphereComponent;
class UProjectileMovementComponent;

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

	// 탄착점이 치명타 존(구) 안인지 판정한다. 반지름 0 이하는 항상 false.
	static bool IsInsideCritZone(const FVector& Center, float Radius, const FVector& ImpactPoint);

	UPROPERTY()
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent;
	
	void SpawnEffect(const FVector& Location, const FRotator& Rotation) const;
	
protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool IsValidOverlap(AActor* OtherActor) const;

	UPROPERTY()
	TObjectPtr<USphereComponent> SphereComponent;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float LifeSpan = 10.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag hitNiagaraTag;
};
