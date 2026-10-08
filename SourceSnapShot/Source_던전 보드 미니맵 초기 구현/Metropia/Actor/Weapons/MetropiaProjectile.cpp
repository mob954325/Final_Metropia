/**
 * @class : 원거리 투사체인 AMetropiaProjectile 클래스. Base Class는 Actor
 * @authors : 이창진
 */


#include "MetropiaProjectile.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Metropia/CollisionChannels.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"

AMetropiaProjectile::AMetropiaProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SphereComponent = CreateDefaultSubobject<USphereComponent>("USphereComponent");
	SetRootComponent(SphereComponent);
	SphereComponent->SetCollisionObjectType(ECC_Projectile);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	SphereComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap);
	SphereComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);


	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>("ProjectileMovementComponent");
	ProjectileMovementComponent->InitialSpeed = 3000.f;
	ProjectileMovementComponent->MaxSpeed = 3000.f;
	ProjectileMovementComponent->ProjectileGravityScale = 0.f;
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

	Destroy();
}

bool AMetropiaProjectile::IsValidOverlap(AActor* OtherActor) const
{
	if (!IsValid(OtherActor))
	{
		return false;
	}

	return OtherActor != GetOwner();
}

