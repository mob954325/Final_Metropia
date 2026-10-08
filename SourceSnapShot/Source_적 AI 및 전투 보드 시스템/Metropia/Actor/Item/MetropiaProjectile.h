/**
 * @class : 원거리 투사체인 AMetropiaProjectile 클래스. Base Class는 Actor
 * @authors : 이창진
 */

/*
* [260714] 사격 시점 치명타 존(구) 저장 필드와 판정 함수, 탄착 피격 이펙트 GameplayCue 실행 추가
* @date 2026-07-14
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
