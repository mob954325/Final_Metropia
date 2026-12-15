#include "MetropiaEnemyWildBoar.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInterface.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "MetropiaEnemyStatsDataAsset.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AMetropiaEnemyWildBoar::AMetropiaEnemyWildBoar()
{
	RushBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("RushBoxComponent"));
	RushBoxComponent->SetupAttachment(RootComponent);
	RushBoxComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 직사각형 예고선 기본값. BP_WildBoar에서 교체할 수 있다.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> WarningMaterial(
		TEXT("/Game/Blueprints/Enemy/Monster/WildBoar/MI_RushWarningLine_WildBoar.MI_RushWarningLine_WildBoar"));
	if (WarningMaterial.Succeeded())
	{
		RushWarningMaterial = WarningMaterial.Object;
	}
}

void AMetropiaEnemyWildBoar::BeginPlay()
{
	Super::BeginPlay();

	RushBoxComponent->OnComponentBeginOverlap.AddDynamic(this, &AMetropiaEnemyWildBoar::OnRushBoxOverlapBegin);
}

void AMetropiaEnemyWildBoar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 예고 데칼은 액터에 붙어 있지 않아 액터가 사라져도 남는다.
	ClearRushWarning();

	Super::EndPlay(EndPlayReason);
}

void AMetropiaEnemyWildBoar::OnEnterPool()
{
	// 예고 데칼은 액터에 붙어 있지 않아 액터가 쉬어도 남는다. 클라이언트 것까지 지운다.
	StopRushWarning();
	ClearRushWarning();
	if (IsValid(RushBoxComponent))
	{
		RushBoxComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AMetropiaEnemyWildBoar::OnResetForReuse()
{
	if (IsValid(RushBoxComponent))
	{
		RushBoxComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AMetropiaEnemyWildBoar::StartRushWarning(const FVector& Direction, float Length, float Duration)
{
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World || !IsValid(RushWarningMaterial) || Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const FVector FlatDirection = Direction.GetSafeNormal2D();
	if (FlatDirection.IsNearlyZero())
	{
		return;
	}

	// 액터 원점은 캡슐 중앙이라 캡슐 바닥 높이로 내려서 지면에 표시한다.
	const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
	const FVector GroundStart = GetActorLocation() - FVector(0.f, 0.f, HalfHeight);

	const AGameStateBase* GameState = World->GetGameState();
	const float ServerStartTime = GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
	MulticastStartRushWarning(GroundStart, FlatDirection, Length, FMath::Max(0.f, Duration), ServerStartTime);
}

void AMetropiaEnemyWildBoar::StopRushWarning()
{
	if (HasAuthority())
	{
		MulticastStopRushWarning();
	}
}

void AMetropiaEnemyWildBoar::MulticastStartRushWarning_Implementation(
	const FVector& GroundStart, const FVector& Direction, float Length, float Duration, float ServerStartTime)
{
	ClearRushWarning();
	if (GetNetMode() == NM_DedicatedServer || !IsValid(RushWarningMaterial))
	{
		return;
	}

	RushWarningOrigin = GroundStart + FVector(0.f, 0.f, 4.f);
	RushWarningDirection = Direction;
	RushWarningTargetLength = Length;
	RushWarningDuration = Duration;
	RushWarningStartServerTime = ServerStartTime;

	// 데칼 X축이 투영(아래) 방향, Y축이 길이 방향, Z축이 폭 방향이다. (머티리얼 U=Y, V=Z)
	const FQuat DecalRotation(FRotationMatrix::MakeFromXY(FVector::DownVector, Direction));

	RushWarningDecal = NewObject<UDecalComponent>(this);
	RushWarningDecal->SetDecalMaterial(RushWarningMaterial);
	RushWarningDecal->SetUsingAbsoluteScale(true);
	RushWarningDecal->DecalSize = FVector(
		RushWarningProjectionDepth, FMath::Max(1.f, RushWarningStartLength) * 0.5f, RushWarningWidth * 0.5f);
	RushWarningDecal->RegisterComponentWithWorld(GetWorld());
	RushWarningDecal->SetWorldLocationAndRotation(RushWarningOrigin, DecalRotation);

	UpdateRushWarning();
	if (Duration > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(
			RushWarningTimerHandle, this, &ThisClass::UpdateRushWarning, 0.016f, true);
	}
}

void AMetropiaEnemyWildBoar::MulticastStopRushWarning_Implementation()
{
	ClearRushWarning();
}

void AMetropiaEnemyWildBoar::UpdateRushWarning()
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(RushWarningDecal))
	{
		return;
	}

	const AGameStateBase* GameState = World->GetGameState();
	const float Now = GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
	const float Alpha = RushWarningDuration > KINDA_SMALL_NUMBER
		? FMath::Clamp((Now - RushWarningStartServerTime) / RushWarningDuration, 0.f, 1.f)
		: 1.f;

	// 돼지 위치에서 시작해 정면으로만 늘어나도록 길이에 맞춰 중심도 함께 옮긴다.
	const float StartLength = FMath::Min(FMath::Max(0.f, RushWarningStartLength), RushWarningTargetLength);
	const float CurrentLength = FMath::Max(1.f, FMath::Lerp(StartLength, RushWarningTargetLength, Alpha));

	RushWarningDecal->DecalSize = FVector(
		FMath::Max(1.f, RushWarningProjectionDepth), CurrentLength * 0.5f, RushWarningWidth * 0.5f);
	RushWarningDecal->SetWorldLocation(RushWarningOrigin + RushWarningDirection * (CurrentLength * 0.5f));
	RushWarningDecal->MarkRenderStateDirty();

	if (Alpha >= 1.f)
	{
		GetWorldTimerManager().ClearTimer(RushWarningTimerHandle);
	}
}

void AMetropiaEnemyWildBoar::ClearRushWarning()
{
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(RushWarningTimerHandle);
	}
	if (IsValid(RushWarningDecal))
	{
		RushWarningDecal->DestroyComponent();
	}
	RushWarningDecal = nullptr;
}

void AMetropiaEnemyWildBoar::StartRush()
{
	bRushHitApplied = false;
	RushBoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetMaxSpeed(RushSpeed);

	if (!RushStartSoundId.IsNone())
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, RushStartSoundId, GetActorLocation());
	}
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
	
	// 한 번의 돌진에서는 처음 부딪혔을 때만 대미지를 준다. (넉백은 계속 적용)
	if (bRushHitApplied)
	{
		return;
	}
	bRushHitApplied = true;

	// 공격 실행 + 피격 대상 전달
	const FGameplayTag AttackEventTag = FGameplayTag::RequestGameplayTag(TEXT("Enemy.Attack.1"));

	FGameplayEventData EventData;
	EventData.EventTag = AttackEventTag;
	EventData.Instigator = this;
	EventData.Target = MetropiaCharacter;

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, AttackEventTag, EventData);
}
