/**
 * @class : 원거리 투사체인 AMetropiaProjectile 클래스. Base Class는 Actor
 * @authors : 이창진
 */

/*
* [260714] 사격 시점 치명타 존(구) 저장 필드와 판정 함수, 탄착 피격 이펙트 GameplayCue 실행 추가
* @date 2026-07-14
*/

#include "MetropiaProjectile.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "MetropiaItemActor.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Metropia/CollisionChannels.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

AMetropiaProjectile::AMetropiaProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SphereComponent = CreateDefaultSubobject<USphereComponent>("USphereComponent");
	SetRootComponent(SphereComponent);
	SphereComponent->SetCollisionObjectType(ECC_Projectile);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetGenerateOverlapEvents(true);
	
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	SphereComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap);
	SphereComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);


	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>("ProjectileMovementComponent");
	ProjectileMovementComponent->InitialSpeed = 3000.f;
	ProjectileMovementComponent->MaxSpeed = 3000.f;
	ProjectileMovementComponent->ProjectileGravityScale = 0.f;
}

/**
 * @brief 나이아가라를 스폰하는 함수
 * @author 이성호
 * @param Location 스폰 할 위치
 * @param Rotation 스폰 할 때 회전 값
 */
void AMetropiaProjectile::SpawnEffect(const FVector& Location, const FRotator& Rotation) const
{
	if (hitNiagaraTag.IsValid())
	{
		UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(this, hitNiagaraTag, Location, Rotation);	
	}
	
}

void AMetropiaProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(LifeSpan);
	SetReplicateMovement(true);
	SphereComponent->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnSphereOverlap);	
}

void AMetropiaProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

/**
 * @brief : Projectile 충돌된 상대의 체력 깎는 로직
 * @details :
 * 		1. OtherActor의 ASC 찾기
 * 		2. DamageEffectParams.SourceAbilitySystemComponent로 GE_Damage Spec 생성
 * 		3. DamageEffectParams.DamageType 태그에 DamageEffectParams.BaseDamage 값 주입
 * 		4. TargetASC에 ApplyGameplayEffectSpecToTarget
 * 		5. 대상 AttributeSet의 IncomingDamage 실행
 * 		6. Health 감소
 *
 * 	@param OverlappedComponent 충돌이 발생한 투사체의 컴포넌트.
 * 	@param OtherActor 충돌한 대상 Actor.
 * 	@param OtherComp 충돌한 대상의 컴포넌트.
 * 	@param OtherBodyIndex 충돌한 대상 컴포넌트의 Body 인덱스.
 * 	@param bFromSweep Sweep 이동 중 발생한 충돌인지 여부.
 * 	@param SweepResult 충돌 결과 정보.
 */
void AMetropiaProjectile::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || !IsValidOverlap(OtherActor))
	{
		return;
	}
	if (OtherActor->ActorHasTag("HitIgnore"))
	{
		return;
	}

	if (!DamageEffectParams.SourceAbilitySystemComponent || !DamageEffectParams.DamageGameplayEffectClass)
	{
		Destroy();
		return;
	}

	if (UAbilitySystemComponent* TargetAbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OtherActor))
	{
		FGameplayEffectContextHandle EffectContext = DamageEffectParams.SourceAbilitySystemComponent->MakeEffectContext();
		EffectContext.AddSourceObject(this);

		FGameplayEffectSpecHandle DamageSpecHandle = DamageEffectParams.SourceAbilitySystemComponent->MakeOutgoingSpec(
			DamageEffectParams.DamageGameplayEffectClass,
			DamageEffectParams.AbilityLevel,
			EffectContext);

		if (DamageSpecHandle.IsValid())
		{
			UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(DamageSpecHandle, DamageEffectParams.DamageType, DamageEffectParams.BaseDamage);
			DamageEffectParams.SourceAbilitySystemComponent->ApplyGameplayEffectSpecToTarget(
				*DamageSpecHandle.Data.Get(),
				TargetAbilitySystemComponent);
		}
	}
	
	// 히트 이펙트 추가
	FVector EffectLocation = SweepResult.ImpactPoint;
	FVector EffectNormal = SweepResult.ImpactNormal;

	if (!bFromSweep || EffectLocation.IsNearlyZero() || EffectNormal.IsNearlyZero())
	{
		EffectLocation = GetActorLocation();
		EffectNormal = -GetActorForwardVector();
	}

	const FRotator EffectRotation = FRotationMatrix::MakeFromZ(EffectNormal).Rotator();

	SpawnEffect(EffectLocation, EffectRotation);

	// 탄착점이 사격 시점 치명타 존 안이면 치명타 큐, 아니면 일반 큐를 실행한다.
	// 서버 ASC의 ExecuteGameplayCue는 내부 멀티캐스트라 각 클라이언트 로컬에서 이펙트 액터가 스폰된다.
	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const bool bCriticalHit = IsInsideCritZone(CritZoneCenter, CritZoneRadius, EffectLocation);
	const FGameplayTag HitCueTag = bCriticalHit
		? GameplayTags.GameplayCue_HitEffect_CriticalImpact
		: GameplayTags.GameplayCue_HitEffect_Impact;

	if (HitCueTag.IsValid() && DamageEffectParams.SourceAbilitySystemComponent)
	{
		FGameplayCueParameters CueParameters;
		CueParameters.Location = EffectLocation;
		CueParameters.Normal = EffectNormal;
		CueParameters.Instigator = GetInstigator();
		CueParameters.SourceObject = this;
		DamageEffectParams.SourceAbilitySystemComponent->ExecuteGameplayCue(HitCueTag, CueParameters);
	}

	Destroy();
}

bool AMetropiaProjectile::IsInsideCritZone(const FVector& Center, const float Radius, const FVector& ImpactPoint)
{
	if (Radius <= 0.f)
	{
		return false;
	}

	return FVector::DistSquared(Center, ImpactPoint) <= FMath::Square(Radius);
}

bool AMetropiaProjectile::IsValidOverlap(AActor* OtherActor) const
{
	if (!IsValid(OtherActor))
	{
		return false;
	}

	return OtherActor != GetOwner();
}

