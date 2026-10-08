/**
 * @class : 원거리 투사체인 AMetropiaProjectile 클래스. Base Class는 Actor
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Metropia/MetropiaAbilityTypes.h"
#include "GameFramework/Actor.h"
#include "MetropiaProjectile.generated.h"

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

	UPROPERTY()
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent;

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
};
