#include "MetropiaEnemyWildBoar.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Components/BoxComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "MetropiaEnemyStatsDataAsset.h"
#include "Abilities/GameplayAbilityTypes.h"

AMetropiaEnemyWildBoar::AMetropiaEnemyWildBoar()
{
	RushBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("RushBoxComponent"));
	RushBoxComponent->SetupAttachment(RootComponent);
	RushBoxComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMetropiaEnemyWildBoar::BeginPlay()
{
	Super::BeginPlay();
	
	RushBoxComponent->OnComponentBeginOverlap.AddDynamic(this, &AMetropiaEnemyWildBoar::OnRushBoxOverlapBegin);
}

void AMetropiaEnemyWildBoar::StartRush()
{
	RushBoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetMaxSpeed(RushSpeed);
}

void AMetropiaEnemyWildBoar::StopRush()
{
	RushBoxComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (const UMetropiaEnemyStatsDataAsset* StatsData = GetStatsData())
	{
		SetMaxSpeed(StatsData->EnemyStats.ChaseMoveSpeed);
	}
}

void AMetropiaEnemyWildBoar::OnRushBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	ACharacter* HitCharacter = Cast<ACharacter>(OtherActor);
	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(HitCharacter);
	if (!MetropiaCharacter)
	{
		return;
	}
	
	// 방향에 따라서 왼쪽 또는 오른쪽으로 밀어낸다.
	const FVector EnemyForward = GetActorForwardVector().GetSafeNormal2D();
	const FVector ToPlayer = MetropiaCharacter->GetActorLocation() - GetActorLocation().GetSafeNormal2D();
	const float CrossZ = FVector::CrossProduct(EnemyForward, ToPlayer).Z;
	
	const float SideSign = CrossZ > 0.f ? 1.f : -1.f;
	FVector LaunchVelocity = FVector::Zero();
	if (!FMath::IsNearlyZero(CrossZ))
	{
		LaunchVelocity = MetropiaCharacter->GetActorRightVector().GetSafeNormal2D() * SideSign * RushKnockBackPower;
	}
	else
	{
		LaunchVelocity = MetropiaCharacter->GetActorRightVector().GetSafeNormal2D() * RushKnockBackPower;
	}
	
	MetropiaCharacter->LaunchCharacter(LaunchVelocity, true, false);
	
	// 공격 실행 + 피격 대상 전달
	const FGameplayTag AttackEventTag = FGameplayTag::RequestGameplayTag(TEXT("Enemy.Attack.1"));

	FGameplayEventData EventData;
	EventData.EventTag = AttackEventTag;
	EventData.Instigator = this;
	EventData.Target = MetropiaCharacter;

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, AttackEventTag, EventData);
}
