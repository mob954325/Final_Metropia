/**
 * @class : 원거리 투사체인 AMetropiaProjectile 클래스. Base Class는 Actor
 * @authors : 이창진
 */

/*
* [260714] 사격 시점 치명타 존(구) 저장 필드와 판정 함수, 탄착 피격 이펙트 GameplayCue 실행 추가
* [260715] 치명타 판정을 데미지 적용 앞으로 이동하고 CriticalDamageMultiplier로 데미지 배율 적용
* [260715] 데미지 계산식(BaseDamage x CriticalDamageMultiplier)을 GE_Damage의 ExecutionCalculation으로 이전
* [261027] 풀에서 다시 쓸 때 트레이서 인스턴스를 새로 만들어 꼬리가 휘어 보이던 문제 수정(KAN-1073)
* @date 2026-10-27
*/

#include "MetropiaProjectile.h"
#include "Metropia/AbilitySystem/MetropiaShotDamageState.h"
#include "Engine/OverlapResult.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "MetropiaItemActor.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Metropia/Niagara/MetropiaNiagaraSubsystem.h"
#include "Metropia/CollisionChannels.h"
#include "Net/UnrealNetwork.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "MetropiaProjectilePoolSubsystem.h"
#include "TimerManager.h"

AMetropiaProjectile::AMetropiaProjectile()
{
	// 발사 가속과 벽 지점 도달 확인에 틱이 필요하다. ( KAN-658 )
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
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
	SphereComponent->SetCollisionResponseToChannel(ECC_EnemyCharacter, ECR_Overlap);


	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>("ProjectileMovementComponent");
	ProjectileMovementComponent->InitialSpeed = 3000.f;
	ProjectileMovementComponent->MaxSpeed = 3000.f;
	ProjectileMovementComponent->ProjectileGravityScale = 0.f;
}

void AMetropiaProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 스폰 순간에만 정해지고 바뀌지 않는다. 처음 한 번만 보낸다.
	DOREPLIFETIME_CONDITION(AMetropiaProjectile, TracerEffectOverride, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AMetropiaProjectile, HitEffectOverride, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AMetropiaProjectile, HitEffectScale, COND_InitialOnly);
}

/**
 * @brief 나이아가라를 스폰하는 함수
 * @author 이성호
 * @param Location 스폰 할 위치
 * @param Rotation 스폰 할 때 회전 값
 */
void AMetropiaProjectile::SpawnEffect(const FVector& Location, const FRotator& Rotation) const
{
	// 무기별 탄착 이펙트가 지정됐으면 그것이 우선이다. ( 261001 )
	if (IsValid(HitEffectOverride))
	{
		// 명중마다 컴포넌트를 새로 만들고 지우지 않도록 엔진 나이아가라 풀을 쓴다. 반환값을 들고 있지 않으므로 AutoRelease가 안전하다. ( 261020 )
		UMetropiaNiagaraSubsystem::ExcludeFromOccludedSilhouette(UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, HitEffectOverride, Location, Rotation, HitEffectScale,
			/*bAutoDestroy=*/true, /*bAutoActivate=*/true, ENCPoolMethod::AutoRelease)); // 캐릭터 실루엣 판정에서 뺀다 ( KAN-1050 )
		return;
	}

	if (hitNiagaraTag.IsValid())
	{
		UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(this, hitNiagaraTag, Location, Rotation);	
	}
	
}

void AMetropiaProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetReplicateMovement(true);
	SphereComponent->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnSphereOverlap);

	// 탄의 트레이서·메시도 "가려진 캐릭터 실루엣" 판정에서 뺀다. 캐릭터 앞을 지날 때 그 모양대로 검게 칠해졌다. ( 261025 : KAN-1050 )
	TInlineComponentArray<UPrimitiveComponent*> VisualComponents(this);
	for (UPrimitiveComponent* Visual : VisualComponents)
	{
		if (Visual && Visual != SphereComponent)
		{
			Visual->SetRenderCustomDepth(true);
			Visual->SetCustomDepthStencilValue(UMetropiaNiagaraSubsystem::SilhouetteExcludedStencilValue);
		}
	}

	// 풀에서 다시 쓸 때 되돌릴 것들을 한 번만 기억해 둔다. ( 261020 )
	TInlineComponentArray<UNiagaraComponent*> TrailComponents(this);
	for (UNiagaraComponent* TrailComponent : TrailComponents)
	{
		if (!DefaultTracerAsset)
		{
			DefaultTracerAsset = TrailComponent->GetAsset();
		}
		if (TrailComponent->bAutoActivate)
		{
			AutoActivateTrailComponents.Add(TrailComponent);
		}
		// 트레이서는 탄이 움직인 뒤에 그려야 한 프레임 전 위치에 남지 않는다.
		if (bStartTrailAtMuzzle && IsValid(ProjectileMovementComponent))
		{
			TrailComponent->PrimaryComponentTick.AddPrerequisite(ProjectileMovementComponent, ProjectileMovementComponent->PrimaryComponentTick);
		}
	}

	StartFlight(/*bReused=*/false);
}

void AMetropiaProjectile::PrepareForReuse(const FTransform& SpawnTransform, AActor* InOwner, APawn* InInstigator)
{
	SetActorLocationAndRotation(SpawnTransform.GetLocation(), SpawnTransform.GetRotation(), false, nullptr, ETeleportType::ResetPhysics);
	SetOwner(InOwner);
	SetInstigator(InInstigator);

	// 어빌리티가 발사마다 넣던 값은 클래스 기본값으로 돌린다. 이전 무기의 이펙트나 데미지가 남으면 안 된다.
	const AMetropiaProjectile* Defaults = GetClass()->GetDefaultObject<AMetropiaProjectile>();
	DamageEffectParams = Defaults->DamageEffectParams;
	CritZoneCenter = Defaults->CritZoneCenter;
	CritZoneRadius = Defaults->CritZoneRadius;
	CriticalDamageMultiplier = Defaults->CriticalDamageMultiplier;
	DamageNumberSplit = Defaults->DamageNumberSplit;
	ShotDamageState.Reset();
	TracerEffectOverride = Defaults->TracerEffectOverride;
	HitEffectOverride = Defaults->HitEffectOverride;
	HitEffectScale = Defaults->HitEffectScale;

	// 탄속은 어빌리티가 전역 배율을 곱해 넣는다(InitialSpeed *= 배율). 기본값으로 돌려놓지 않으면 쏠 때마다 계속 빨라진다.
	if (IsValid(ProjectileMovementComponent) && IsValid(Defaults->ProjectileMovementComponent))
	{
		ProjectileMovementComponent->InitialSpeed = Defaults->ProjectileMovementComponent->InitialSpeed;
		ProjectileMovementComponent->MaxSpeed = Defaults->ProjectileMovementComponent->MaxSpeed;
	}
}

/**
 * @brief 발사 준비. 처음에는 BeginPlay가, 풀에서 다시 쓸 때는 풀이 부른다. ( 261020 )
 * @details 예전 BeginPlay가 하던 일을 그대로 옮겼다. 재사용 때만 하는 일은 bReused로 갈라 둔다.
 *			BP의 BeginPlay는 다시 돌리지 않는다. 투사체 BP의 BeginPlay는 "지난/이번 위치 거리가 MinDistancePerFrame
 *			이하면 파괴"하는 옛 로직이라, 같은 자리에서 연사할 때 다시 돌리면 탄이 나오자마자 지워진다.
 */
void AMetropiaProjectile::StartFlight(bool bReused)
{
	bInFlight = true;

	if (bReused)
	{
		SetActorHiddenInGame(false);
		SetActorEnableCollision(true);

		// 트레이서 시뮬레이션 인스턴스를 버리고 새로 만든다. ( 261027 : KAN-1073 )
		// Activate(true)로 리셋만 하면 이전 비행의 위치·방향 상태가 남아, 새 자리에서 처음 그리는 꼬리가
		// 이전 방향으로 뻗었다가 휘어 보였다(탄 자체는 직선으로 난다). 처음 스폰한 탄과 같은 상태에서 시작한다.
		TInlineComponentArray<UNiagaraComponent*> ReusedTrailComponents(this);
		for (UNiagaraComponent* TrailComponent : ReusedTrailComponents)
		{
			TrailComponent->DestroyInstance();
		}

		if (IsValid(ProjectileMovementComponent))
		{
			// 처음 스폰 때 InitializeComponent가 하던 계산을 다시 한다: 기본 속도 방향 x InitialSpeed.
			const AMetropiaProjectile* Defaults = GetClass()->GetDefaultObject<AMetropiaProjectile>();
			const UProjectileMovementComponent* DefaultMovement = IsValid(Defaults) ? Defaults->ProjectileMovementComponent.Get() : nullptr;
			FVector Direction = IsValid(DefaultMovement) ? DefaultMovement->Velocity.GetSafeNormal() : FVector::ForwardVector;
			if (!IsValid(DefaultMovement) || DefaultMovement->bInitialVelocityInLocalSpace)
			{
				Direction = GetActorRotation().RotateVector(Direction);
			}
			ProjectileMovementComponent->SetUpdatedComponent(GetRootComponent());
			ProjectileMovementComponent->Velocity = Direction * ProjectileMovementComponent->InitialSpeed;
			ProjectileMovementComponent->SetComponentTickEnabled(true);
			ProjectileMovementComponent->UpdateComponentVelocity();
		}
	}

	// 수명. 풀 투사체는 액터를 지우면 안 되니 타이머로 비행만 끝낸다. 나머지는 예전과 같다.
	if (bPooled)
	{
		GetWorldTimerManager().SetTimer(LifeSpanTimerHandle, this, &ThisClass::FinishFlight, FMath::Max(LifeSpan, KINDA_SMALL_NUMBER), false);
	}
	else
	{
		SetLifeSpan(LifeSpan);
	}

	LaunchLocation = GetActorLocation();
	CacheBlockingHit();

	// 무기별 트레이서. 아래 배속/총구 시작 처리가 바뀐 에셋 기준으로 돌도록 먼저 갈아 끼운다. ( 261001 )
	if (IsValid(TracerEffectOverride))
	{
		if (UNiagaraComponent* TrailComponent = FindComponentByClass<UNiagaraComponent>())
		{
			TrailComponent->SetAsset(TracerEffectOverride);
			if (TrailComponent->bAutoActivate)
			{
				TrailComponent->Activate(true);
			}
		}
	}
	else if (bReused && DefaultTracerAsset)
	{
		// 이전 무기가 바꿔 끼운 트레이서를 BP 원본으로 되돌린다.
		if (UNiagaraComponent* TrailComponent = FindComponentByClass<UNiagaraComponent>())
		{
			if (TrailComponent->GetAsset() != DefaultTracerAsset)
			{
				TrailComponent->SetAsset(DefaultTracerAsset);
			}
		}
	}

	if (bReused)
	{
		// 비행이 끝날 때 꺼 둔 트레이서를 새 자리에서 처음부터 다시 켠다.
		for (const TWeakObjectPtr<UNiagaraComponent>& WeakTrail : AutoActivateTrailComponents)
		{
			if (UNiagaraComponent* TrailComponent = WeakTrail.Get())
			{
				TrailComponent->Activate(true);
			}
		}
	}

	if (!FMath::IsNearlyEqual(TrailTimeDilation, 1.0f))
	{
		TInlineComponentArray<UNiagaraComponent*> TrailComponents(this);
		for (UNiagaraComponent* TrailComponent : TrailComponents)
		{
			TrailComponent->SetCustomTimeDilation(TrailTimeDilation);
		}
	}

	if (bStartTrailAtMuzzle)
	{
		TInlineComponentArray<UNiagaraComponent*> TrailComponents(this);
		for (UNiagaraComponent* TrailComponent : TrailComponents)
		{
			if (!TrailComponent->IsActive())
			{
				TrailComponent->Activate(true);
			}
			// 아직 총구에 있는 지금 한 틱 돌려 첫 점을 찍는다. 그 뒤 탄이 움직이면 꼬리가 총구에서부터 이어진다.
			// (탄이 움직인 뒤에 그리도록 하는 틱 선후 관계는 BeginPlay에서 한 번만 건다.)
			TrailComponent->AdvanceSimulation(1, 1.f / 60.f);
		}
	}

	BeginLaunchAcceleration();
	UpdateTickNeed();
}

void AMetropiaProjectile::UpdateTickNeed()
{
	// 틱은 발사 가속과 "기억해 둔 벽 지점을 지났는가" 확인에만 쓴다. 둘 다 없으면 끈다. ( 261020 )
	// 이동은 ProjectileMovement, 트레이서는 나이아가라가 각자 틱하므로 액터 틱이 꺼져도 탄은 그대로 날아간다.
	SetActorTickEnabled(bInFlight && (bLaunchAccelerating || bHasBlockingHit));
}

void AMetropiaProjectile::FinishFlight()
{
	if (!bInFlight)
	{
		return;
	}
	bInFlight = false;
	ShotDamageState.Reset();

	// 풀을 거치지 않은 투사체는 예전 그대로 파괴한다.
	if (!bPooled)
	{
		Destroy();
		return;
	}

	GetWorldTimerManager().ClearTimer(LifeSpanTimerHandle);

	// 화면과 이동은 지금 바로 멈춘다.
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	if (IsValid(ProjectileMovementComponent))
	{
		ProjectileMovementComponent->StopMovementImmediately();
		ProjectileMovementComponent->SetComponentTickEnabled(false);
	}
	TInlineComponentArray<UNiagaraComponent*> TrailComponents(this);
	for (UNiagaraComponent* TrailComponent : TrailComponents)
	{
		TrailComponent->DeactivateImmediate();
	}

	// 충돌 끄기는 다음 틱에 한다. 지금은 겹침 알림을 도는 중일 수 있다(명중이 겹침에서 온다).
	GetWorldTimerManager().SetTimerForNextTick(this, &ThisClass::ReturnToPool);
}

void AMetropiaProjectile::ReturnToPool()
{
	SetActorEnableCollision(false);

	UMetropiaProjectilePoolSubsystem* Pool = GetWorld() ? GetWorld()->GetSubsystem<UMetropiaProjectilePoolSubsystem>() : nullptr;
	if (!Pool || !Pool->Release(this))
	{
		Destroy();
	}
}

void AMetropiaProjectile::NotifyActorBeginOverlap(AActor* OtherActor)
{
	if (!bInFlight)
	{
		return;
	}
	Super::NotifyActorBeginOverlap(OtherActor);
}

void AMetropiaProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::EndPlay(EndPlayReason);
}

/**
 * @brief 발사 시점에 한 번만 앞을 훑어 막히는 지점을 기억한다.
 * @details 탄은 한 프레임에 몇 미터를 건너뛰므로, 현재 위치만 보는 겹침 판정으로는 그 사이의
 *			벽을 통째로 지나칠 수 있다. 발사 방향은 발사 후 바뀌지 않으니 한 번만 훑어두면 된다.
 *
 *			ECC_Projectile 채널을 쓴다. 이 프로젝트에서 벽(BlockObjects 프로파일)은 이 채널을
 *			Block하고 폰은 Overlap하므로, 단일 라인 트레이스에는 벽만 잡힌다.
 *			덕분에 적 명중 판정은 손대지 않고 벽만 막을 수 있다.
 * @note TAG : 투사체 벽 관통 방지 지점 ( 260911 : KAN-658 )
 */
void AMetropiaProjectile::CacheBlockingHit()
{
	bHasBlockingHit = false;

	const UWorld* World = GetWorld();
	if (!bStopAtBlockingGeometry || !IsValid(World))
	{
		return;
	}

	const FVector MuzzleLocation = GetActorLocation();
	const FVector ShotDirection = GetActorForwardVector();

	// 시작점을 총구가 아니라 쏜 사람 몸에서 잡는다.
	//
	// 캐릭터가 벽에 붙어 조준하면 총만 벽 바깥으로 삐져나온다. 그 상태로 쏘면 탄이 처음부터
	// 벽 '바깥'에서 태어나므로, 총구에서 앞만 보는 트레이스로는 벽을 볼 수가 없다.
	// 몸에서 출발하면 몸과 총구 사이에 낀 벽도 같은 트레이스 한 번에 걸린다.
	const AActor* OwnerActor = GetOwner();
	const FVector TraceStart = IsValid(OwnerActor) ? OwnerActor->GetActorLocation() : MuzzleLocation;
	const FVector TraceEnd = MuzzleLocation + ShotDirection * FMath::Max(100.f, BlockingTraceRange);

	// 총구는 쏜 사람의 몸과 손에 든 총 안에 있다. 그쪽은 빼고 본다.
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaProjectileBlocking), false, this);
	if (IsValid(OwnerActor))
	{
		QueryParams.AddIgnoredActor(OwnerActor);

		TArray<AActor*> AttachedActors;
		const_cast<AActor*>(OwnerActor)->GetAttachedActors(AttachedActors, true, true);
		QueryParams.AddIgnoredActors(AttachedActors);
	}

	FHitResult Hit;
	bool bBlocked = World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Projectile, QueryParams);

	// 일부 벽은 탄 채널을 막지 않아(BlockAll 계열이 Projectile을 Overlap) 탄이 뚫고 나갔다. 레이저와 같은 기준으로,
	// 눈에 보이는 고정 지형(WorldStatic/WorldDynamic, 폰 제외)에서도 막는다. 더 가까운 쪽을 쓴다. ( 261023 : KAN-1031 )
	FHitResult VisibleHit;
	const FVector VisibleEnd = bBlocked ? FVector(Hit.ImpactPoint) : TraceEnd;
	if (World->LineTraceSingleByChannel(VisibleHit, TraceStart, VisibleEnd, ECC_Visibility, QueryParams))
	{
		const UPrimitiveComponent* VisibleComponent = VisibleHit.GetComponent();
		const ECollisionChannel ObjectType = VisibleComponent ? VisibleComponent->GetCollisionObjectType() : ECC_MAX;
		if ((ObjectType == ECC_WorldStatic || ObjectType == ECC_WorldDynamic) && !Cast<APawn>(VisibleHit.GetActor()))
		{
			Hit = VisibleHit;
			bBlocked = true;
		}
	}
	if (!bBlocked)
	{
		// 앞이 비어 있으면 막을 것이 없다. 기존 수명(LifeSpan)대로 날아간다.
		return;
	}

	bHasBlockingHit = true;
	BlockingLocation = Hit.ImpactPoint;
	BlockingNormal = Hit.ImpactNormal.IsNearlyZero() ? -GetActorForwardVector() : FVector(Hit.ImpactNormal);
	BlockingActor = Hit.GetActor();
	// 벽이 총구보다 뒤에 있으면(= 총구가 이미 벽 바깥으로 나가 있으면) 진행 거리 0으로 둔다.
	// 그러면 첫 틱에 바로 막혀서, 벽 바깥에 탄이 그려지는 일이 없다.
	const float DistanceAlongShot = FVector::DotProduct(BlockingLocation - MuzzleLocation, ShotDirection);
	BlockingDistanceSquared = DistanceAlongShot <= 0.f ? 0.f : FMath::Square(DistanceAlongShot);

	// 어디서 막힐 예정인지 남긴다. "탄이 왜 저기서 멈추느냐"를 로그만으로 가릴 수 있어야 한다.
	UE_LOG(
		LogGameplayTags,
		Log,
		TEXT("[Projectile][Block] %s 에서 막힘. 거리 %.0fcm, 지점 %s"),
		*GetNameSafe(BlockingActor.Get()),
		FMath::Sqrt(BlockingDistanceSquared),
		*BlockingLocation.ToCompactString());
}

bool AMetropiaProjectile::HasReachedBlockingPoint() const
{
	return bHasBlockingHit
		&& FVector::DistSquared(LaunchLocation, GetActorLocation()) >= BlockingDistanceSquared;
}

/**
 * @brief 발사 직후 가속 구간을 시작한다.
 * @details 순항 속도는 어빌리티가 전역 배율까지 곱해 넣어준 값이라, 여기서 현재 속도를 읽어
 *          그대로 목표로 삼는다. 그래야 기획이 잡은 탄속을 건드리지 않는다.
 *          시작 속도만 낮춰 첫 몇 프레임이 총구 근처에 찍히게 만든다. ( 260911 )
 */
void AMetropiaProjectile::BeginLaunchAcceleration()
{
	if (!IsValid(ProjectileMovementComponent))
	{
		return;
	}

	CruiseSpeed = ProjectileMovementComponent->Velocity.Size();
	if (CruiseSpeed <= KINDA_SMALL_NUMBER)
	{
		// 속도가 아직 없으면(설정 누락 등) 가속할 것도 없다.
		return;
	}

	const float StartSpeed = CalculateLaunchSpeed(
		CruiseSpeed, LaunchSpeedFraction, LaunchAccelerationDuration, LaunchAccelerationExponent, 0.f);
	if (!bUseLaunchAcceleration || FMath::IsNearlyEqual(StartSpeed, CruiseSpeed))
	{
		return;
	}

	LaunchElapsedSeconds = 0.f;
	bLaunchAccelerating = true;

	ProjectileMovementComponent->Velocity =
		ProjectileMovementComponent->Velocity.GetSafeNormal() * StartSpeed;
	SetActorTickEnabled(true);
}

/**
 * @brief 가속 구간 동안 매 틱 속도를 끌어올린다. 끝나면 틱을 끈다.
 * @details 방향은 건드리지 않고 크기만 바꾼다. 명중 판정과 치명타 존은 위치 기반이라
 *          속도 곡선이 바뀌어도 결과가 달라지지 않는다.
 */
void AMetropiaProjectile::UpdateLaunchAcceleration(float DeltaTime)
{
	if (!bLaunchAccelerating || !IsValid(ProjectileMovementComponent))
	{
		return;
	}

	LaunchElapsedSeconds += DeltaTime;

	const float Speed = CalculateLaunchSpeed(
		CruiseSpeed, LaunchSpeedFraction, LaunchAccelerationDuration,
		LaunchAccelerationExponent, LaunchElapsedSeconds);

	const FVector Direction = ProjectileMovementComponent->Velocity.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		bLaunchAccelerating = false;
		UpdateTickNeed();
		return;
	}

	ProjectileMovementComponent->Velocity = Direction * Speed;

	if (LaunchElapsedSeconds >= LaunchAccelerationDuration)
	{
		// 순항에 도달했다. 확인할 벽 지점이 남아 있으면 틱을 계속 돌리고, 없으면 끈다. ( 261020 )
		bLaunchAccelerating = false;
		UpdateTickNeed();
	}
}

/**
 * @brief 발사 직후 가속 구간의 현재 속도.
 * @details 순수 함수라 자동화 테스트로 곡선을 고정해 둘 수 있다. ( 260911 )
 */
float AMetropiaProjectile::CalculateLaunchSpeed(
	float CruiseSpeedIn, float SpeedFraction, float Duration, float Exponent, float Elapsed)
{
	// 가속을 쓸 이유가 없는 설정이면 곧바로 순항 속도다.
	if (Duration <= 0.f || SpeedFraction >= 1.f || Elapsed >= Duration)
	{
		return CruiseSpeedIn;
	}

	const float ClampedFraction = FMath::Clamp(SpeedFraction, 0.f, 1.f);
	const float ClampedElapsed = FMath::Max(0.f, Elapsed);
	const float SafeExponent = FMath::Max(0.01f, Exponent);

	const float Alpha = FMath::Pow(ClampedElapsed / Duration, SafeExponent);
	return CruiseSpeedIn * (ClampedFraction + (1.f - ClampedFraction) * Alpha);
}

void AMetropiaProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bInFlight)
	{
		return;
	}

	UpdateLaunchAcceleration(DeltaTime);

	// 속도를 갱신한 뒤에 확인해야 이번 프레임 이동까지 반영된다.
	if (HasReachedBlockingPoint())
	{
		// 벽을 지나쳐 간 만큼 되돌려 탄착점을 벽 표면에 맞춘다.
		SetActorLocation(BlockingLocation);
		HandleProjectileHit(BlockingActor.Get(), BlockingLocation, BlockingNormal);
	}
}

/**
 * @brief : Projectile 충돌된 상대의 체력 깎는 로직
 * @details :
 * 		1. OtherActor의 ASC 찾기
 * 		2. DamageEffectParams.SourceAbilitySystemComponent로 GE_Damage Spec 생성
 * 		3. DamageEffectParams.DamageType 태그에 BaseDamage, Damage.CriticalMultiplier 태그에 치명타 배율(비치명타면 1.0) 주입
 * 		4. TargetASC에 ApplyGameplayEffectSpecToTarget (실제 곱셈은 GE_Damage의 UMetropiaDamageExecCalculation이 계산)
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
	if (!bInFlight || !HasAuthority() || !IsValidOverlap(OtherActor))
	{
		return;
	}
	if (OtherActor->ActorHasTag("HitIgnore"))
	{
		return;
	}

	// 탄착점/노멀을 먼저 계산한다. 치명타 판정(데미지 배율)과 히트 이펙트 큐가 같은 값을 공유한다.
	FVector EffectLocation = SweepResult.ImpactPoint;
	FVector EffectNormal = SweepResult.ImpactNormal;

	if (!bFromSweep || EffectLocation.IsNearlyZero() || EffectNormal.IsNearlyZero())
	{
		EffectLocation = GetActorLocation();
		EffectNormal = -GetActorForwardVector();
	}

	HandleProjectileHit(OtherActor, EffectLocation, EffectNormal);
}

/**
 * @brief 겹침과 벽 판정이 공유하는 충돌 처리.
 * @details 탄착점과 노멀은 호출자가 정한다. 겹침은 겹침 결과에서, 벽 판정은 발사 시점에
 *			기억해 둔 지점에서 가져온다. 어느 쪽이 먼저 걸리든 여기서 비행이 끝난다(FinishFlight).
 *			벽처럼 ASC가 없는 대상은 데미지만 건너뛰고 이펙트와 큐는 그대로 돈다.
 *			( 260911 : KAN-658 - 벽 판정을 추가하면서 공용화 )
 */
float AMetropiaProjectile::ComputeExplosionDamageScale(float Distance, float Radius, float Falloff)
{
	if (Radius <= 0.f)
	{
		return 0.f;
	}

	if (Distance >= Radius)
	{
		return 0.f;
	}

	const float SafeDistance = FMath::Max(0.f, Distance);
	const float SafeFalloff = FMath::Clamp(Falloff, 0.f, 1.f);

	// 감쇠 0이면 반경 안 어디서든 그대로, 1이면 가장자리에서 0이 된다.
	return 1.f - SafeFalloff * (SafeDistance / Radius);
}

void AMetropiaProjectile::ApplyDamageTo(AActor* TargetActor, float DamageScale, float CriticalMultiplier)
{
	if (!IsValid(TargetActor) || DamageScale <= 0.f)
	{
		return;
	}

	if (!DamageEffectParams.SourceAbilitySystemComponent || !DamageEffectParams.DamageGameplayEffectClass)
	{
		return;
	}

	// 벽·프랍에는 ASC가 없다. 그 경우 데미지 없이 이펙트만 나간다.
	UAbilitySystemComponent* TargetAbilitySystemComponent =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (!TargetAbilitySystemComponent)
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = DamageEffectParams.SourceAbilitySystemComponent->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	FGameplayEffectSpecHandle DamageSpecHandle = DamageEffectParams.SourceAbilitySystemComponent->MakeOutgoingSpec(
		DamageEffectParams.DamageGameplayEffectClass,
		DamageEffectParams.AbilityLevel,
		EffectContext);

	if (!DamageSpecHandle.IsValid())
	{
		return;
	}

	// One shot may execute GE_Damage only once on each target. Failed setup
	// above does not consume the target; ordinary weapons have no registry.
	if (ShotDamageState && !ShotDamageState->TryRegisterHit(TargetActor))
	{
		return;
	}

	// 실제 곱셈(BaseDamage x CriticalMultiplier)은 GE_Damage의 ExecutionCalculation(UMetropiaDamageExecCalculation)이 계산한다.
	// 여기서는 치명타 판정(위치 기반)과 폭발 거리 감쇠만 하고, 값을 SetByCaller로 전달만 한다.
	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
		DamageSpecHandle, DamageEffectParams.DamageType, DamageEffectParams.BaseDamage * DamageScale);
	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
		DamageSpecHandle, FMetropiaGameplayTags::Get().Damage_CriticalMultiplier, CriticalMultiplier);

	DamageEffectParams.SourceAbilitySystemComponent->ApplyGameplayEffectSpecToTarget(
		*DamageSpecHandle.Data.Get(), TargetAbilitySystemComponent);
}

void AMetropiaProjectile::ApplyExplosionDamage(const FVector& Origin, AActor* DirectHitActor)
{
	if (ExplosionRadius <= 0.f)
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 폰만 본다. 벽·프랍은 어차피 ASC가 없어 ApplyDamageTo에서 걸러지지만,
	// 질의 단계에서 줄여 두는 편이 싸다.
	FCollisionObjectQueryParams ObjectQuery;
	ObjectQuery.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaProjectileExplosion), /*bTraceComplex=*/false);
	QueryParams.AddIgnoredActor(this);
	if (AActor* ProjectileOwner = GetOwner())
	{
		// 쏜 사람이 자기 폭발에 맞으면 안 된다.
		QueryParams.AddIgnoredActor(ProjectileOwner);
	}

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(
		Overlaps, Origin, FQuat::Identity, ObjectQuery, FCollisionShape::MakeSphere(ExplosionRadius), QueryParams);

	// 한 액터가 여러 컴포넌트로 겹칠 수 있다. 액터 단위로 한 번만 때린다.
	TSet<AActor*> AlreadyDamaged;
	if (IsValid(DirectHitActor))
	{
		// 직격 대상은 위에서 이미 최대 데미지로 맞았다.
		AlreadyDamaged.Add(DirectHitActor);
	}

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* TargetActor = Overlap.GetActor();
		if (!IsValid(TargetActor) || AlreadyDamaged.Contains(TargetActor))
		{
			continue;
		}

		if (TargetActor->ActorHasTag(TEXT("HitIgnore")))
		{
			continue;
		}

		AlreadyDamaged.Add(TargetActor);

		const float Distance = FVector::Dist(Origin, TargetActor->GetActorLocation());
		const float DamageScale = ComputeExplosionDamageScale(Distance, ExplosionRadius, ExplosionDamageFalloff);

		// 폭발은 치명타 판정을 하지 않는다. 탄착점 기준 구 판정이 범위 피해와 맞지 않는다.
		ApplyDamageTo(TargetActor, DamageScale, 1.f);
	}
}

void AMetropiaProjectile::HandleProjectileHit(AActor* HitActor, const FVector& ImpactPoint, const FVector& ImpactNormal)
{
	if (!bInFlight)
	{
		return;
	}

	if (!DamageEffectParams.SourceAbilitySystemComponent || !DamageEffectParams.DamageGameplayEffectClass)
	{
		FinishFlight();
		return;
	}

	AActor* OtherActor = HitActor;
	const FVector EffectLocation = ImpactPoint;
	const FVector EffectNormal = ImpactNormal;

	// 탄착점이 사격 시점 치명타 존 안이면 치명타. 데미지 배율과 큐 선택에 모두 쓴다.
	const bool bCriticalHit = IsInsideCritZone(CritZoneCenter, CritZoneRadius, EffectLocation);

	// 벽은 ASC가 없다. ApplyDamageTo가 그 경우를 걸러낸다.
	ApplyDamageTo(OtherActor, 1.f, bCriticalHit ? CriticalDamageMultiplier : 1.f);

	// 폭발 무기는 직격 대상 하나로 끝나지 않는다. 반경 안의 나머지도 같이 맞는다. ( 260922 : KAN-741 )
	// 벽에 맞아 터진 경우에도 주변 적이 맞아야 하므로 직격 대상 유무와 무관하게 부른다.
	ApplyExplosionDamage(EffectLocation, OtherActor);

	// 히트 이펙트 추가
	const FRotator EffectRotation = FRotationMatrix::MakeFromZ(EffectNormal).Rotator();

	SpawnEffect(EffectLocation, EffectRotation);

	// 치명타면 치명타 큐, 아니면 일반 큐를 실행한다.
	// 서버 ASC의 ExecuteGameplayCue는 내부 멀티캐스트라 각 클라이언트 로컬에서 이펙트 액터가 스폰된다.
	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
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
		// 혈흔 등 피격 대상 기반 코스메틱 이펙트가 "누가 맞았는지" 알 수 있도록 대상 루트 컴포넌트를 함께 전달한다.
		CueParameters.TargetAttachComponent = IsValid(OtherActor) ? OtherActor->GetRootComponent() : nullptr;
		DamageEffectParams.SourceAbilitySystemComponent->ExecuteGameplayCue(HitCueTag, CueParameters);
	}

	// 풀 투사체는 풀로, 아니면 예전처럼 파괴한다. ( 261020 )
	FinishFlight();
}

/**
 * @brief 치명타 위치인지 확인하는 함수
 * @author 강성근
 * @param Center 판정구의 중심벡터
 * @param Radius 판정구의 반지름
 * @param ImpactPoint 충돌위치
 */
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

