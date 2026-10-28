#include "MetropiaBulletRainField.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

// 탄막이 어디에 찍히는지 눈으로 본다. 나이아가라가 안 보일 때 자리 문제인지 애셋 문제인지 가른다.
// 켜기: 콘솔에 `Metropia.BulletRain.Debug 1`  /  끄기: `Metropia.BulletRain.Debug 0`
static TAutoConsoleVariable<int32> CVarMetropiaBulletRainDebug(
	TEXT("Metropia.BulletRain.Debug"),
	0,
	TEXT("1이면 탄착 자리에 디버그 구를 그린다. 0이면 끈다."),
	ECVF_Cheat);

#define METROPIA_BULLETRAIN_LOG(Format, ...) 	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][BulletRain] ") Format, ##__VA_ARGS__)

AMetropiaBulletRainField::AMetropiaBulletRainField()
{
	// 피해는 타이머가 준다. 매 프레임 할 일이 없다.
	PrimaryActorTick.bCanEverTick = false;

	// 나이아가라를 붙일 자리가 필요하다. 루트가 없으면 SpawnSystemAttached가 붙을 곳을 못 찾는다.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// 이 액터가 쓸 연출은 하나뿐이라 기본값으로 박아둔다. BP에서 따로 지정할 필요가 없고,
	// 파이썬에는 문자열로 GameplayTag를 만드는 API가 없어서 스크립트로 채우기도 어렵다.
	RainNiagaraTag = FGameplayTag::RequestGameplayTag(FName("Niagara.Skill.BulletRain"), false);
}

int32 AMetropiaBulletRainField::ComputeDamageTickCount(float Duration, float Interval)
{
	// 0으로 나누면 무한이 된다. 간격이 없으면 피해도 없다고 본다.
	if (Interval <= 0.f || Duration <= 0.f)
	{
		return 0;
	}

	// 3.0 / 0.5 가 부동소수 오차로 5.999...로 떨어져 한 번을 덜 주는 일을 막는다.
	return FMath::FloorToInt32(Duration / Interval + KINDA_SMALL_NUMBER);
}

float AMetropiaBulletRainField::ComputeImpactInterval(const int32 ImpactsPerSecond)
{
	if (ImpactsPerSecond <= 0)
	{
		return 0.f;
	}

	return 1.f / static_cast<float>(ImpactsPerSecond);
}

FVector2D AMetropiaBulletRainField::RandomPointInCircle(FRandomStream& Stream, const float Radius)
{
	if (Radius <= 0.f)
	{
		return FVector2D::ZeroVector;
	}

	const float Angle = Stream.FRandRange(0.f, 2.f * PI);

	// 제곱근을 씌우지 않으면 가운데에 몰린다. 면적이 반지름의 제곱에 비례하기 때문이다.
	const float Distance = Radius * FMath::Sqrt(Stream.FRand());

	return FVector2D(Distance * FMath::Cos(Angle), Distance * FMath::Sin(Angle));
}

bool AMetropiaBulletRainField::IsInsideTargetRadius(const FVector& Center, const FVector& Target, float Radius)
{
	// 반지름이 0 이하면 아무도 맞지 않는다. 실수로 0을 넣었을 때 전체 피해가 되면 안 된다.
	if (Radius <= 0.f)
	{
		return false;
	}

	return FVector::DistSquared2D(Center, Target) <= FMath::Square(Radius);
}

void AMetropiaBulletRainField::Activate(
	const FDamageEffectParams& InDamageEffectParams, float InRadius, float InDuration, float InDamageInterval)
{
	DamageEffectParams = InDamageEffectParams;
	Radius = InRadius;
	RemainingDamageTicks = ComputeDamageTickCount(InDuration, InDamageInterval);

	if (RainNiagaraTag.IsValid())
	{
		// 연출은 피해와 독립이다. 태그가 데이터애셋에 등록돼 있지 않아도 피해는 그대로 들어간다.
		// 지속시간 뒤에 Deactivate로 직접 끄므로 컴포넌트를 들고 있다. 풀링하면 먼저 끝났을 때 남의 이펙트를 끌 수 있어 끈다.
		RainComponent = UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAttached(
			this, RainNiagaraTag, GetRootComponent(), NAME_None, FVector::ZeroVector, FRotator::ZeroRotator,
			FVector(1.f), EAttachLocation::KeepRelativeOffset, /*bAllowPooling=*/false);

		METROPIA_BULLETRAIN_LOG(TEXT("rain niagara tag=%s component=%s"),
			*RainNiagaraTag.ToString(), *GetNameSafe(RainComponent));

		if (RainComponent)
		{
			// 원 크기와 지속시간을 나이아가라에 넘겨 연출과 판정이 어긋나지 않게 한다.
			RainComponent->SetVariableFloat(TEXT("User.Radius"), Radius);
			RainComponent->SetVariableFloat(TEXT("User.Duration"), InDuration);
		}
	}

	// 탄착 연출. 피해 주기(0.5초)로는 탄막처럼 안 보여서 훨씬 촘촘하게 따로 돈다.
	// 등록된 탄막 시스템이 있든 없든 이건 돈다. 연출이 비는 것을 막는 쪽이 중요하다.
	StartImpactEffects(InDuration);

	if (RemainingDamageTicks <= 0)
	{
		// 줄 피해가 없으면 연출만 잠깐 보여주고 사라진다.
		SetLifeSpan(FMath::Max(InDuration, 0.1f));
		return;
	}

	// 첫 피해를 한 주기 뒤에 준다. 스폰 순간 바로 때리면 "떨어지기도 전에 맞는" 느낌이 난다.
	GetWorldTimerManager().SetTimer(
		DamageTimerHandle, this, &AMetropiaBulletRainField::ApplyDamageTick,
		InDamageInterval, true, InDamageInterval);
}

void AMetropiaBulletRainField::StartImpactEffects(const float InDuration)
{
	const float Interval = ComputeImpactInterval(ImpactsPerSecond);
	if (!ImpactEffect || Interval <= 0.f || InDuration <= 0.f)
	{
		METROPIA_BULLETRAIN_LOG(TEXT("impacts skipped effect=%s interval=%.4f duration=%.2f"),
			*GetNameSafe(ImpactEffect), Interval, InDuration);
		return;
	}

	// 스폰할 때마다 시드를 새로 잡는다. 고정 시드면 매번 같은 자리에 같은 무늬가 찍힌다.
	ImpactStream.Initialize(FMath::Rand());
	SpawnedImpactCount = 0;

	METROPIA_BULLETRAIN_LOG(TEXT("impacts begin effect=%s interval=%.4f radius=%.1f center=%s"),
		*GetNameSafe(ImpactEffect), Interval, Radius, *GetActorLocation().ToString());

	GetWorldTimerManager().SetTimer(
		ImpactTimerHandle, this, &AMetropiaBulletRainField::SpawnImpactTick, Interval, true, 0.f);
}

FVector AMetropiaBulletRainField::FindGroundLocation(const FVector2D& Offset) const
{
	const FVector Center = GetActorLocation();
	const FVector Column(Center.X + Offset.X, Center.Y + Offset.Y, Center.Z);

	const UWorld* World = GetWorld();
	if (!World)
	{
		return Column;
	}

	// 위에서 아래로 훑어 실제 바닥을 찾는다. 경사나 계단에서도 탄착이 바닥에 붙는다.
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaBulletRainImpact), true, this);
	QueryParams.AddIgnoredActor(GetOwner());

	FHitResult Hit;
	const FVector Start = Column + FVector(0.f, 0.f, GroundTraceHeight);
	const FVector End = Column - FVector(0.f, 0.f, GroundTraceHeight);

	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams))
	{
		return Hit.ImpactPoint;
	}

	return Column;
}

void AMetropiaBulletRainField::SpawnImpactTick()
{
	if (!ImpactEffect)
	{
		return;
	}

	const FVector2D Offset = RandomPointInCircle(ImpactStream, Radius);
	const FVector Location = FindGroundLocation(Offset);

	UNiagaraComponent* Spawned = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		this, ImpactEffect, Location, FRotator::ZeroRotator,
		FVector(ImpactScale), /*bAutoDestroy=*/true, /*bAutoActivate=*/true, ENCPoolMethod::AutoRelease);

	++SpawnedImpactCount;

	// 첫 발만 남긴다. 3초에 40발이라 매번 찍으면 로그를 못 읽는다.
	if (SpawnedImpactCount == 1)
	{
		METROPIA_BULLETRAIN_LOG(TEXT("first impact at=%s component=%s active=%s scale=%.2f"),
			*Location.ToString(), *GetNameSafe(Spawned),
			Spawned && Spawned->IsActive() ? TEXT("true") : TEXT("false"), ImpactScale);
	}

	if (CVarMetropiaBulletRainDebug.GetValueOnGameThread() != 0)
	{
		DrawDebugSphere(GetWorld(), Location, 40.f, 8, FColor::Yellow, false, 1.0f, 0, 2.f);
	}
}

void AMetropiaBulletRainField::ApplyDamageTick()
{
	TArray<AActor*> Targets;
	CollectTargets(Targets);

	for (AActor* Target : Targets)
	{
		UAbilitySystemComponent* TargetAbilitySystemComponent =
			UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
		if (!TargetAbilitySystemComponent
			|| !DamageEffectParams.SourceAbilitySystemComponent
			|| !DamageEffectParams.DamageGameplayEffectClass)
		{
			continue;
		}

		FGameplayEffectContextHandle EffectContext =
			DamageEffectParams.SourceAbilitySystemComponent->MakeEffectContext();
		EffectContext.AddSourceObject(this);

		FGameplayEffectSpecHandle DamageSpecHandle =
			DamageEffectParams.SourceAbilitySystemComponent->MakeOutgoingSpec(
				DamageEffectParams.DamageGameplayEffectClass,
				DamageEffectParams.AbilityLevel,
				EffectContext);

		if (!DamageSpecHandle.IsValid())
		{
			continue;
		}

		// 실제 곱셈은 GE_Damage의 UMetropiaDamageExecCalculation이 한다. 여기서는 값만 넘긴다.
		// 이 스킬에는 치명타가 없으므로 배율 1.0을 넣어 곱셈이 그대로 통과하게 둔다.
		UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
			DamageSpecHandle, DamageEffectParams.DamageType, DamageEffectParams.BaseDamage);
		UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
			DamageSpecHandle, FMetropiaGameplayTags::Get().Damage_CriticalMultiplier, 1.f);

		DamageEffectParams.SourceAbilitySystemComponent->ApplyGameplayEffectSpecToTarget(
			*DamageSpecHandle.Data.Get(), TargetAbilitySystemComponent);
	}

	--RemainingDamageTicks;

	if (RemainingDamageTicks <= 0)
	{
		GetWorldTimerManager().ClearTimer(DamageTimerHandle);
		GetWorldTimerManager().ClearTimer(ImpactTimerHandle);

		METROPIA_BULLETRAIN_LOG(TEXT("impacts end count=%d rainComponent=%s"),
			SpawnedImpactCount, *GetNameSafe(RainComponent));

		// 마지막 피해 직후 바로 지우면 탄막이 뚝 끊긴다. 나이아가라가 잦아들 시간을 준다.
		if (RainComponent)
		{
			RainComponent->Deactivate();
		}
		SetLifeSpan(1.0f);
	}
}

void AMetropiaBulletRainField::CollectTargets(TArray<AActor*>& OutTargets) const
{
	OutTargets.Reset();

	const UWorld* World = GetWorld();
	if (!World || Radius <= 0.f)
	{
		return;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaBulletRainField), false, GetOwner());
	QueryParams.AddIgnoredActor(GetOwner());

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByChannel(
		Overlaps, GetActorLocation(), FQuat::Identity, ECC_Pawn,
		FCollisionShape::MakeSphere(Radius), QueryParams);

	const FVector Center = GetActorLocation();

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();

		// AMetropiaProjectile::IsValidOverlap과 같은 규칙이다. 여기서만 팀 판정을 새로 들이면
		// 총알은 맞는데 스킬은 안 맞는 대상이 생긴다.
		if (!IsValid(Candidate) || Candidate == GetOwner())
		{
			continue;
		}

		// 구 오버랩은 3차원이라 위아래로 멀리 있는 것도 걸린다. 수평으로 다시 거른다.
		if (!IsInsideTargetRadius(Center, Candidate->GetActorLocation(), Radius))
		{
			continue;
		}

		OutTargets.AddUnique(Candidate);
	}
}
