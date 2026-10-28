#include "MetropiaEnemyPumpkin.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameplayEffect.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "Metropia/Enemy/MetropiaEnemyPoolSubsystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AMetropiaEnemyPumpkin::AMetropiaEnemyPumpkin()
{
	DetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DetectionSphere"));
	DetectionSphere->SetupAttachment(GetRootComponent());
	DetectionSphere->SetSphereRadius(450.f);
	DetectionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DetectionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	DetectionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DetectionSphere->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FClassFinder<UGameplayEffect> DamageEffect(
		TEXT("/Game/Blueprints/AbilitySystem/Metropia/Effects/GE_Damage"));
	if (DamageEffect.Succeeded())
	{
		ExplosionDamageEffectClass = DamageEffect.Class;
	}
}

void AMetropiaEnemyPumpkin::SetState(EEnemyState NewState)
{
	if (bExplosionAttackPending && NewState != EEnemyState::Dead && NewState != EEnemyState::Attack)
	{
		return;
	}

	const EEnemyState PreviousState = GetState();
	Super::SetState(NewState);
	if (HasAuthority() && PreviousState != EEnemyState::Chase && GetState() == EEnemyState::Chase)
	{
		TryStartSelfDestructForOverlappingPlayers();
	}
}

void AMetropiaEnemyPumpkin::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority() || !DetectionSphere)
	{
		return;
	}

	DetectionSphere->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnDetectionSphereBeginOverlap);
	DetectionSphere->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnDetectionSphereEndOverlap);

	TryStartSelfDestructForOverlappingPlayers();
}

void AMetropiaEnemyPumpkin::TryStartSelfDestructForOverlappingPlayers()
{
	if (!HasAuthority() || GetState() != EEnemyState::Chase || !DetectionSphere ||
		!IsValid(GetBlackboardPlayer()))
	{
		return;
	}

	// Covers players already inside the sphere when the AI enters Chase.
	TArray<AActor*> OverlappingActors;
	DetectionSphere->GetOverlappingActors(OverlappingActors, ACharacter::StaticClass());
	for (AActor* Candidate : OverlappingActors)
	{
		TryStartSelfDestruct(Candidate);
		if (FuseStartServerTime >= 0.f)
		{
			break;
		}
	}
}

ACharacter* AMetropiaEnemyPumpkin::GetBlackboardPlayer() const
{
	const AMetropiaEnemyAIControllerBase* AIController =
		Cast<AMetropiaEnemyAIControllerBase>(GetController());
	const UBlackboardComponent* Blackboard = AIController ? AIController->GetBlackboardComponent() : nullptr;
	ACharacter* Player = Blackboard
		? Cast<ACharacter>(Blackboard->GetValueAsObject(AIController->GetPlayerKeyName())) : nullptr;
	return IsValid(Player) && Player->IsPlayerControlled() &&
		(!Player->Implements<UMetropiaCombatInterface>() ||
			!IMetropiaCombatInterface::Execute_IsDead(Player)) ? Player : nullptr;
}

void AMetropiaEnemyPumpkin::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ExplosionTimerHandle);
	StopWarningEffects();
	Super::EndPlay(EndPlayReason);
}

void AMetropiaEnemyPumpkin::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, FuseStartServerTime);
}

void AMetropiaEnemyPumpkin::OnDetectionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{	
	if (GetState() == EEnemyState::Chase)
	{
		TryStartSelfDestruct(OtherActor);		
	}
}

void AMetropiaEnemyPumpkin::OnDetectionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex)
{
	TryCancelSelfDestructOnExit(OtherActor);
}

void AMetropiaEnemyPumpkin::TryCancelSelfDestructOnExit(AActor* LeavingActor)
{
	const ACharacter* LeavingPlayer = Cast<ACharacter>(LeavingActor);
	if (!HasAuthority() || !bCancelSelfDestructOnExit || FuseStartServerTime < 0.f ||
		bExplosionCommitted || !DetectionSphere || !IsValid(LeavingPlayer) ||
		!LeavingPlayer->IsPlayerControlled())
	{
		return;
	}

	// One player leaving must not cancel a fuse while another player is still nearby.
	TArray<AActor*> OverlappingActors;
	DetectionSphere->GetOverlappingActors(OverlappingActors, ACharacter::StaticClass());
	for (AActor* Candidate : OverlappingActors)
	{
		const ACharacter* Character = Cast<ACharacter>(Candidate);
		if (IsValid(Character) && Character->IsPlayerControlled() &&
			(!Character->Implements<UMetropiaCombatInterface>() ||
				!IMetropiaCombatInterface::Execute_IsDead(Character)))
		{
			return;
		}
	}

	AActor* BlackboardPlayer = GetBlackboardPlayer();
	CancelSelfDestruct();
	SetState(IsValid(BlackboardPlayer) ? EEnemyState::Chase : EEnemyState::Idle);
}

void AMetropiaEnemyPumpkin::TryStartSelfDestruct(AActor* Candidate)
{
	const ACharacter* Character = Cast<ACharacter>(Candidate);
	if (!HasAuthority() || GetState() != EEnemyState::Chase ||
		FuseStartServerTime >= 0.f || bExplosionCommitted ||
		!IsValid(GetBlackboardPlayer()) ||
		!IsValid(Character) || !Character->IsPlayerControlled() ||
		(Character->Implements<UMetropiaCombatInterface>() &&
			IMetropiaCombatInterface::Execute_IsDead(Character)) ||
		IMetropiaCombatInterface::Execute_IsDead(this) ||
		(AttributeSet && AttributeSet->GetHealth() <= 0.f))
	{
		return;
	}

	StartSelfDestruct();
}

void AMetropiaEnemyPumpkin::StartSelfDestruct()
{
	FuseStartServerTime = GetServerTimeSeconds();
	ForceNetUpdate();
	StartWarningEffects();
	GetWorldTimerManager().SetTimer(ExplosionTimerHandle, this, &ThisClass::BeginExplosionAttack,
		GetTotalFuseDuration(), false);
}

void AMetropiaEnemyPumpkin::OnRep_FuseStartServerTime()
{
	if (FuseStartServerTime >= 0.f && !IMetropiaCombatInterface::Execute_IsDead(this))
	{
		// A quick exit and re-entry may replicate only the new start time.
		StopWarningEffects();
		StartWarningEffects();
	}
	else
	{
		StopWarningEffects();
	}
}

void AMetropiaEnemyPumpkin::StartWarningEffects()
{
	if (GetNetMode() == NM_DedicatedServer || bWarningEffectsActive || !GetWorld() ||
		FuseStartServerTime < 0.f)
	{
		return;
	}

	bWarningEffectsActive = true;
	// Do not capture the temporary hit overlay as the warning's original material.
	RestoreHitOverlay();
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		OriginalOverlayMaterial = MeshComponent->GetOverlayMaterial();
	}

	NextFlashToggleServerTime = GetServerTimeSeconds();
	NextWarningSoundServerTime = GetServerTimeSeconds();
	UpdateWarningEffects();
	GetWorldTimerManager().SetTimer(WarningTimerHandle, this, &ThisClass::UpdateWarningEffects, 0.03f, true);
}

void AMetropiaEnemyPumpkin::EvaluateWarningPace(float Elapsed, float& OutFlashHalfPeriod, float& OutSoundInterval)
{
	const float First = FMath::Max(0.05f, WarningDuration);
	const float Second = FMath::Max(0.05f, AcceleratingDuration);
	const float Third = FMath::Max(0.05f, ImminentDuration);
	const float SoundBase = FMath::Max(0.05f, WarningSoundInterval);

	if (Elapsed < First)
	{
		const float Alpha = FMath::Clamp(Elapsed / First, 0.f, 1.f);
		// 1단계: if (Elapsed < First) 내부
		OutFlashHalfPeriod = FMath::Lerp(FirstFlashStartHalfPeriod, FirstFlashEndHalfPeriod, Alpha);
		OutSoundInterval = FMath::Lerp(SoundBase, SoundBase * 0.75f, Alpha);
		
		if (CurrentSoundID != SecondWarningSoundId)
		{
			CurrentSoundID = SecondWarningSoundId;
		}
	}
	else if (Elapsed < First + Second)
	{
		const float Alpha = FMath::Clamp((Elapsed - First) / Second, 0.f, 1.f);
		// 2단계: else if (Elapsed < First + Second) 내부
		OutFlashHalfPeriod = FMath::Lerp(SecondFlashStartHalfPeriod, SecondFlashEndHalfPeriod, Alpha);
		OutSoundInterval = FMath::Lerp(SoundBase * 0.75f, SoundBase * 0.4f, Alpha);
		if (CurrentSoundID != ThirdWarningSoundId)
		{
			CurrentSoundID = ThirdWarningSoundId;
		}
	}
	else
	{
		const float Alpha = FMath::Clamp((Elapsed - First - Second) / Third, 0.f, 1.f);
		// 3단계: else 내부
		OutFlashHalfPeriod = FMath::Lerp(ThirdFlashStartHalfPeriod, ThirdFlashEndHalfPeriod, Alpha);
		OutSoundInterval = FMath::Lerp(SoundBase * 0.4f, SoundBase * 0.2f, Alpha);
		if (CurrentSoundID != FirstWarningSoundId)
		{
			CurrentSoundID = FirstWarningSoundId;
		}
	}
	// EvaluateWarningPace() 마지막
	OutFlashHalfPeriod = FMath::Max(0.03f, OutFlashHalfPeriod);
	OutSoundInterval = FMath::Max(0.05f, OutSoundInterval);
}

void AMetropiaEnemyPumpkin::UpdateWarningEffects()
{
	if (!bWarningEffectsActive || FuseStartServerTime < 0.f || !GetWorld())
	{
		return;
	}

	const float Now = GetServerTimeSeconds();
	const float Elapsed = FMath::Max(0.f, Now - FuseStartServerTime);
	if (Elapsed >= GetTotalFuseDuration())
	{
		SetWarningVisible(true);
		GetWorldTimerManager().ClearTimer(WarningTimerHandle);
		return;
	}

	float FlashHalfPeriod = 0.f;
	float SoundInterval = 0.f;
	EvaluateWarningPace(Elapsed, FlashHalfPeriod, SoundInterval);
	/*if (Now >= NextFlashToggleServerTime)
	{
		SetWarningVisible(!bWarningVisible);
		NextFlashToggleServerTime = Now + FlashHalfPeriod;
	}
	if (!CurrentSoundID.IsNone() && Now >= NextWarningSoundServerTime)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, CurrentSoundID, GetActorLocation());
		NextWarningSoundServerTime = Now + SoundInterval;
	}*/	
	// 깜빡임과 동일하게 하려면.
	if (Now >= NextFlashToggleServerTime)
	{
		SetWarningVisible(!bWarningVisible);
		NextFlashToggleServerTime = Now + FlashHalfPeriod;

		// 경고 효과가 켜지는 순간에만 소리 재생
		if (bWarningVisible && !CurrentSoundID.IsNone())
		{
			UMetropiaSoundFunctionLibrary::PlaySFX(this, CurrentSoundID, GetActorLocation());
		}
	}
}

void AMetropiaEnemyPumpkin::SetWarningVisible(bool bVisible)
{
	bWarningVisible = bVisible;
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetOverlayMaterial(bVisible && IsValid(WarningMaterial)
			? WarningMaterial.Get() : OriginalOverlayMaterial.Get());
	}
}

void AMetropiaEnemyPumpkin::StopWarningEffects()
{
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(WarningTimerHandle);
	}
	if (bWarningEffectsActive)
	{
		SetWarningVisible(false);
	}
	bWarningEffectsActive = false;
	OriginalOverlayMaterial = nullptr;
}

void AMetropiaEnemyPumpkin::CancelSelfDestruct()
{
	GetWorldTimerManager().ClearTimer(ExplosionTimerHandle);
	bExplosionAttackPending = false;
	StopWarningEffects();
	if (HasAuthority() && FuseStartServerTime >= 0.f)
	{
		FuseStartServerTime = -1.f;
		ForceNetUpdate();
	}
}

void AMetropiaEnemyPumpkin::OnEnterPool()
{
	// 자폭으로 제거되는 경우 Explode가 bExplosionCommitted를 켠 채 온다. 다음 생에서 Die가 막히지 않게 모두 처음으로 돌린다.
	CancelSelfDestruct();
	GetWorldTimerManager().ClearTimer(ExplosionTimerHandle);
	StopWarningEffects();
	bExplosionCommitted = false;
	bExplosionAttackPending = false;
}

void AMetropiaEnemyPumpkin::OnResetForReuse()
{
	bExplosionCommitted = false;
	bExplosionAttackPending = false;
	if (FuseStartServerTime >= 0.f)
	{
		FuseStartServerTime = -1.f;
		ForceNetUpdate();
	}
}

void AMetropiaEnemyPumpkin::Die_Implementation(AActor* SourceActor)
{
	if (bExplosionCommitted)
	{
		return;
	}
	CancelSelfDestruct();
	Super::Die_Implementation(SourceActor);
}

void AMetropiaEnemyPumpkin::OnHit_Implementation(AActor* SourceActor, AActor* TargetActor)
{
	const bool bWasChasing = GetState() == EEnemyState::Chase;
	AActor* BlackboardPlayer = bWasChasing ? GetBlackboardPlayer() : nullptr;
	Super::OnHit_Implementation(SourceActor, TargetActor);

	if (!HasAuthority() || !bWasChasing || IMetropiaCombatInterface::Execute_IsDead(this) ||
		(AttributeSet && AttributeSet->GetHealth() <= 0.f))
	{
		return;
	}
	if (!IsValid(BlackboardPlayer) && FuseStartServerTime < 0.f)
	{
		return;
	}

	// 피격 시 체이싱으로 상태 변경 후 폭발하도록 실행
	SetState(EEnemyState::Chase);
	if (IsValid(BlackboardPlayer))
	{
		TryStartSelfDestruct(BlackboardPlayer);
	}
}

float AMetropiaEnemyPumpkin::GetServerTimeSeconds() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.f;
	}
	const AGameStateBase* GameState = World->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

float AMetropiaEnemyPumpkin::GetTotalFuseDuration() const
{
	return FMath::Max(0.05f, WarningDuration) + FMath::Max(0.05f, AcceleratingDuration) +
		FMath::Max(0.05f, ImminentDuration);
}

void AMetropiaEnemyPumpkin::BeginExplosionAttack()
{
	if (!HasAuthority() || bExplosionCommitted || FuseStartServerTime < 0.f)
	{
		return;
	}
	if (IMetropiaCombatInterface::Execute_IsDead(this))
	{
		CancelSelfDestruct();
		return;
	}
	if (AttributeSet && AttributeSet->GetHealth() <= 0.f)
	{
		Die_Implementation(nullptr);
		return;
	}

	bExplosionAttackPending = true;
	SetState(EEnemyState::Attack);
	if (AMetropiaEnemyAIControllerBase* AIController =
		Cast<AMetropiaEnemyAIControllerBase>(GetController()))
	{
		AIController->StopMovement();
	}

	const float Delay = FMath::Max(0.f, ExplosionAttackDelay);
	if (Delay <= KINDA_SMALL_NUMBER)
	{
		Explode();
	}
	else
	{
		GetWorldTimerManager().SetTimer(ExplosionTimerHandle, this, &ThisClass::Explode, Delay, false);
	}
}

void AMetropiaEnemyPumpkin::Explode()
{
	if (!HasAuthority() || bExplosionCommitted)
	{
		return;
	}
	if (IMetropiaCombatInterface::Execute_IsDead(this))
	{
		CancelSelfDestruct();
		return;
	}
	if (AttributeSet && AttributeSet->GetHealth() <= 0.f)
	{
		Die_Implementation(nullptr);
		return;
	}

	bExplosionCommitted = true;
	const FVector Origin = GetActorLocation();
	MulticastPlayExplosionEffects(Origin);
	ApplyExplosionDamage(Origin);
	// 풀 적은 파괴하지 않고 풀로 돌려보낸다. 풀 적이 아니면 예전처럼 Destroy된다. ( 261022 )
	UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(this);
}

void AMetropiaEnemyPumpkin::MulticastPlayExplosionEffects_Implementation(const FVector& Origin)
{
	StopWarningEffects();
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (IsValid(ExplosionNiagaraSystem))
	{
		// 폭발은 반환값을 쓰지 않는 일회성 이펙트라 엔진 나이아가라 풀을 쓴다. ( 261022 )
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ExplosionNiagaraSystem, Origin, FRotator::ZeroRotator,
			FVector(1.f), /*bAutoDestroy=*/true, /*bAutoActivate=*/true, ENCPoolMethod::AutoRelease);
	}
	if (!ExplosionSoundId.IsNone())
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, ExplosionSoundId, Origin);
	}
	if (ExplosionCameraShakeClass)
	{
		const float InnerRadius = FMath::Max(0.f, ExplosionCameraShakeInnerRadius);
		const float OuterRadius = FMath::Max(InnerRadius, ExplosionCameraShakeOuterRadius);
		UGameplayStatics::PlayWorldCameraShake(this, ExplosionCameraShakeClass, Origin,
			InnerRadius, OuterRadius, FMath::Max(0.f, ExplosionCameraShakeFalloff));
	}
}

void AMetropiaEnemyPumpkin::ApplyExplosionDamage(const FVector& Origin)
{
	if (!HasAuthority() || ExplosionRadius <= 0.f || ExplosionDamage <= 0.f || !ExplosionDamageEffectClass)
	{
		return;
	}

	UWorld* World = GetWorld();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponent();
	if (!World || !SourceASC)
	{
		return;
	}

	const FGameplayTag DamageTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Damage.Physical")), false);
	if (!DamageTag.IsValid())
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
	EffectContext.AddSourceObject(this);
	FGameplayEffectSpecHandle DamageSpec = SourceASC->MakeOutgoingSpec(ExplosionDamageEffectClass, 1.f, EffectContext);
	if (!DamageSpec.IsValid())
	{
		return;
	}
	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(DamageSpec, DamageTag, ExplosionDamage);
	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
		DamageSpec, FMetropiaGameplayTags::Get().Damage_CriticalMultiplier, 1.f);

	FCollisionObjectQueryParams ObjectQuery;
	ObjectQuery.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaPumpkinExplosion), false);
	QueryParams.AddIgnoredActor(this);
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, ObjectQuery,
		FCollisionShape::MakeSphere(ExplosionRadius), QueryParams);

	TSet<AActor*> DamagedActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ACharacter* Target = Cast<ACharacter>(Overlap.GetActor());
		if (!IsValid(Target) || !Target->IsPlayerControlled() || DamagedActors.Contains(Target) ||
			FVector::DistSquared(Origin, Target->GetActorLocation()) > FMath::Square(ExplosionRadius) ||
			(Target->Implements<UMetropiaCombatInterface>() &&
				IMetropiaCombatInterface::Execute_IsDead(Target)))
		{
			continue;
		}

		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
		if (!TargetASC)
		{
			continue;
		}
		DamagedActors.Add(Target);
		SourceASC->ApplyGameplayEffectSpecToTarget(*DamageSpec.Data.Get(), TargetASC);
	}
}
