/*
* [261015] 플레이어 처치 시 몬스터 태그로 퀘스트 처치 수 통지
* [261019] 플레이어 처치 시 DungeonGameMode 처치 수 집계
*/
// @date 2026-10-15
// @date 2026-10-19
#include "MetropiaEnemyCharacterBase.h"

#include "Metropia/Vision/MetropiaVisibilityGatedComponent.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Actor/BattleBoard/MetropiaLootableActor.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyWidgetComponent.h"
#include "Metropia/Components/Character/MetropiaHitStopComponent.h"
#include "Metropia/Components/GAS/MetropiaAbilitySetupComponent.h"
#include "Metropia/Components/GAS/MetropiaCombatComponent.h"
#include "Metropia/Components/GAS/MetropiaLifeStateComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameMode.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "AbilitySystemComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Metropia/Enemy/MetropiaEnemyPoolSubsystem.h"
#include "Animation/AnimInstance.h"

struct FInv_ItemDropRateFragment;

AMetropiaEnemyCharacterBase::AMetropiaEnemyCharacterBase()
{
	// 빈 Tick이었다. 적 수만큼 틱이 등록되기만 하고 하는 일이 없었다. ( 260917 : KAN-713 )
	// 블루프린트에서 Event Tick을 쓰면 키즈멧 컴파일러가 이 값을 다시 켜주므로 BP 쪽은 영향이 없다.
	PrimaryActorTick.bCanEverTick = false;
	

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AMetropiaEnemyAIControllerBase::StaticClass();

	AbilitySystemComponent = CreateDefaultSubobject<UMetropiaAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AbilitySetupComponent = CreateDefaultSubobject<UMetropiaAbilitySetupComponent>("AbilitySetupComponent");
	AttributeSet = CreateDefaultSubobject<UMetropiaAttributeSet>("AttributeSet");
	CombatComponent = CreateDefaultSubobject<UMetropiaCombatComponent>("CombatComponent");
	LifeStateComponent = CreateDefaultSubobject<UMetropiaLifeStateComponent>("MetropiaLifeState");
	EnemyWidgetComponent = CreateDefaultSubobject<UMetropiaEnemyWidgetComponent>("WidgetComponent");
	// InteractionIconComponent = CreateDefaultSubobject<UMetropiaInteractionIconComponent>("InteractionIconComponent"); // 상호작용 아이콘 ( 260727 : 강성근 )
	InventoryComponent = CreateDefaultSubobject<UInv_InventoryComponent>("InventoryComponent");
	VisibilityGatedComponent = CreateDefaultSubobject<UMetropiaVisibilityGatedComponent>("VisibilityGatedComponent");
	HitStopComponent = CreateDefaultSubobject<UMetropiaHitStopComponent>("HitStopComponent"); // 피격 히트스톱 ( 260908 : KAN-590 )
	
	LeftEyeSphereComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftEyeSphereComponent"));
	LeftEyeSphereComponent->SetupAttachment(GetMesh());
	LeftEyeSphereComponent->SetRenderCustomDepth(true);
	LeftEyeSphereComponent->SetCustomDepthStencilValue(3);
	LeftEyeSphereComponent->ComponentTags.Add(TEXT("IgnoreVisibilityGating"));
	LeftEyeSphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	RightEyeSphereComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightEyeSphereComponent"));
	RightEyeSphereComponent->SetupAttachment(GetMesh());
	RightEyeSphereComponent->SetRenderCustomDepth(true);
	RightEyeSphereComponent->SetCustomDepthStencilValue(3);
	RightEyeSphereComponent->ComponentTags.Add(TEXT("IgnoreVisibilityGating"));
	RightEyeSphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMetropiaEnemyCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ResetHitKnockBackDamage();
	Super::EndPlay(EndPlayReason);
}

void AMetropiaEnemyCharacterBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	CacheInitialPoolState();
}

// ===== 풀링 ( 261022 ) =====
// 설계: Content/Developers/user/EnemyPooling/Design.md

FMetropiaEnemyPoolEvent& AMetropiaEnemyCharacterBase::OnEnemyActivated()
{
	static FMetropiaEnemyPoolEvent Event;
	return Event;
}

void AMetropiaEnemyCharacterBase::CacheInitialPoolState()
{
	if (bInitialStateCached)
	{
		return;
	}
	bInitialStateCached = true;

	bInitialBlockChase = bBlockChase;
	bInitialInvulnerable = bIsInvulnerable;

	if (const UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		InitialMaxWalkSpeed = Movement->MaxWalkSpeed;
	}
	if (IsValid(VisibilityGatedComponent))
	{
		bInitialManageWidgetVisibility = VisibilityGatedComponent->bManageWidgetVisibility;
	}
	if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		InitialCapsuleCollisionEnabled = Capsule->GetCollisionEnabled();
	}
	if (const USkeletalMeshComponent* MeshComp = GetMesh())
	{
		InitialMeshRelativeTransform = MeshComp->GetRelativeTransform();
		InitialMeshCollisionProfile = MeshComp->GetCollisionProfileName();
		InitialMeshCollisionEnabled = MeshComp->GetCollisionEnabled();
	}
}

namespace
{
	// 되돌릴 속성과 순서. 최대치를 먼저 맞춰야 현재치가 PreAttributeChange의 Clamp에 잘리지 않는다.
	TArray<FGameplayAttribute> GetPoolRestoredAttributes()
	{
		return {
			UMetropiaAttributeSet::GetMaxHealthAttribute(),
			UMetropiaAttributeSet::GetHealthAttribute(),
			UMetropiaAttributeSet::GetMaxManaAttribute(),
			UMetropiaAttributeSet::GetManaAttribute(),
			UMetropiaAttributeSet::GetMaxStaminaAttribute(),
			UMetropiaAttributeSet::GetStaminaAttribute(),
			UMetropiaAttributeSet::GetMoveSpeedMultiplierAttribute()
		};
	}
}

void AMetropiaEnemyCharacterBase::CacheInitialAttributes()
{
	InitialAttributeValues.Reset();
	if (!HasAuthority() || !IsValid(AbilitySystemComponent))
	{
		return;
	}

	for (const FGameplayAttribute& Attribute : GetPoolRestoredAttributes())
	{
		InitialAttributeValues.Add(AbilitySystemComponent->GetNumericAttributeBase(Attribute));
	}
}

void AMetropiaEnemyCharacterBase::RestoreInitialAttributes()
{
	const TArray<FGameplayAttribute> Attributes = GetPoolRestoredAttributes();
	if (!IsValid(AbilitySystemComponent) || InitialAttributeValues.Num() != Attributes.Num())
	{
		return;
	}

	for (int32 Index = 0; Index < Attributes.Num(); ++Index)
	{
		AbilitySystemComponent->SetNumericAttributeBase(Attributes[Index], InitialAttributeValues[Index]);
	}
}

void AMetropiaEnemyCharacterBase::ClearPoolTimers()
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(DissolveTimerHandle);
		TimerManager.ClearTimer(CapsuleLocationSyncTimerHandle);
		TimerManager.ClearTimer(AirKnockBackTimeoutHandle);
	}

	ResetHitKnockBackDamage();
	RestoreHitOverlay();
	if (IsValid(HitStopComponent))
	{
		HitStopComponent->CancelHitStop();
	}
	CustomTimeDilation = 1.f;
	bInAirKnockBack = false;
}

void AMetropiaEnemyCharacterBase::ApplyPooledIdleState(bool bIdle)
{
	SetActorHiddenInGame(bIdle);
	SetActorEnableCollision(!bIdle);
	SetActorTickEnabled(!bIdle && PrimaryActorTick.bCanEverTick);

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetComponentTickEnabled(!bIdle);
	}
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		// 쉬는 동안 애님 평가를 멈춘다. 숨겨도 애님은 계속 도는 컴포넌트다.
		MeshComp->bPauseAnims = bIdle;
	}
	if (IsValid(VisibilityGatedComponent))
	{
		VisibilityGatedComponent->SetGatingActive(!bIdle);
	}
}

void AMetropiaEnemyCharacterBase::RestoreVisualsForReuse()
{
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (Capsule)
	{
		Capsule->SetCollisionEnabled(InitialCapsuleCollisionEnabled);
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		// 래그돌로 떨어져 나간 메시를 캡슐에 다시 붙이고 처음 자리로 돌린다.
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetAllBodiesSimulatePhysics(false);
		MeshComp->SetPhysicsBlendWeight(0.f);
		if (Capsule)
		{
			MeshComp->AttachToComponent(Capsule, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		MeshComp->SetRelativeTransform(InitialMeshRelativeTransform);
		if (!InitialMeshCollisionProfile.IsNone())
		{
			MeshComp->SetCollisionProfileName(InitialMeshCollisionProfile);
		}
		MeshComp->SetCollisionEnabled(InitialMeshCollisionEnabled);

		// 죽는 순간의 애님 상태(사망 상태/몽타주)가 남아 있으면 되살아나서도 사망 애니메이션으로 움직인다.
		// 몽타주를 끊고 애님 인스턴스를 다시 초기화해 상태 머신을 처음(Entry)부터 시작시킨다. ( 261022 )
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.f);
		}
		MeshComp->InitAnim(/*bForceReinit=*/true);
	}

	for (int32 Index = 0; Index < DeathMaterialInstances.Num(); ++Index)
	{
		if (UMaterialInstanceDynamic* MID = DeathMaterialInstances[Index])
		{
			MID->SetScalarParameterValue(TEXT("DissolveAmount"),
				InitialDissolveAmounts.IsValidIndex(Index) ? InitialDissolveAmounts[Index] : 0.f);
		}
	}

	RestoreHitOverlay();
}

void AMetropiaEnemyCharacterBase::EnterPool()
{
	if (!HasAuthority() || bPooledIdle)
	{
		return;
	}

	// 사망 후 제거 타이머가 남아 있으면 쉬는 적이 다시 반환 처리된다.
	SetLifeSpan(0.f);
	ClearPoolTimers();
	OnEnterPool();

	// 쉬는 동안 체력바가 남아 있지 않게 숨긴다. (죽은 적은 이미 숨겨져 있다.)
	if (IsValid(EnemyWidgetComponent))
	{
		EnemyWidgetComponent->HiddenWidget();
	}

	if (AMetropiaEnemyAIControllerBase* AIController = Cast<AMetropiaEnemyAIControllerBase>(GetController()))
	{
		AIController->ResetForReuse();
	}
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	// 스포너가 집계를 줄일 수 있도록 한 번만 알리고 비운다.
	OnReleasedToPool.Broadcast(this);
	OnReleasedToPool.Clear();

	bPooledIdle = true;
	ApplyPooledIdleState(true);
	ForceNetUpdate();
}

bool AMetropiaEnemyCharacterBase::ResetForReuse(const FTransform& SpawnTransform)
{
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World || !bPooledIdle)
	{
		return false;
	}

	bPooledIdle = false;
	ClearPoolTimers();

	// 생사와 상태. SetState는 Dead에서 막히고 컨트롤러를 요구하므로 직접 되돌린다.
	if (IsValid(LifeStateComponent))
	{
		LifeStateComponent->ResetForReuse();
	}
	currentState = EEnemyState::Idle;
	bBlockChase = bInitialBlockChase;
	bIsInvulnerable = bInitialInvulnerable;
	lastAttackTime = -100000.f;
	IncomingHitDamage = 0.f;
	IncomingWeaponKnockBackPower = 0.f;
	IncomingAirKnockBack = FMetropiaAirKnockBack();
	StateBeforeAirKnockBack = EEnemyState::Idle;
	bSkipDropOnDead = false;
	bHasStartedDissolve = false;
	DissolveStartTime = 0.f;

	// GAS와 체력. 아직 쉬는 상태(숨김)에서 값을 맞춰, 체력이 차오르는 모습이 화면에 보이지 않게 한다.
	// 시작 어빌리티는 다시 부여하지 않는다(중복 방지, Ghost가 캐시한 핸들 유지). 이펙트를 걷어내고 속성을 처음 값으로 되돌린다.
	if (IsValid(AbilitySystemComponent))
	{
		AbilitySystemComponent->CancelAllAbilities();
		AbilitySystemComponent->RemoveActiveEffects(FGameplayEffectQuery());
	}
	RestoreInitialAttributes();
	if (IsValid(AttributeSet))
	{
		AttributeSet->SetIncomingDamage(0.f);
	}

	if (IsValid(InventoryComponent))
	{
		InventoryComponent->ResetToInitialItems();
	}

	// 체력바는 값이 다 맞춰진 뒤에 보간 없이 갱신한다. 이후 보이는 것은 시야 게이팅이 맡는다.
	if (IsValid(VisibilityGatedComponent))
	{
		VisibilityGatedComponent->bManageWidgetVisibility = bInitialManageWidgetVisibility;
	}
	if (IsValid(EnemyWidgetComponent))
	{
		EnemyWidgetComponent->ResetForReuse();
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->ClearAccumulatedForces();
		Movement->SetDefaultMovementMode();
		Movement->MaxWalkSpeed = InitialMaxWalkSpeed;
	}

	RestoreVisualsForReuse();
	ApplyPooledIdleState(false);

	// SpawnActor(AdjustIfPossibleButDontSpawnIfColliding)와 같은 규칙으로 자리를 찾는다.
	FVector Location = SpawnTransform.GetLocation();
	const FRotator Rotation = SpawnTransform.Rotator();
	if (!World->FindTeleportSpot(this, Location, Rotation) || !TeleportTo(Location, Rotation, false, true))
	{
		EnterPool();
		return false;
	}

	if (IsValid(VisibilityGatedComponent))
	{
		VisibilityGatedComponent->OnVisibilityChanged.AddUniqueDynamic(this, &AMetropiaEnemyCharacterBase::SetDeactiveEyeGlow);
		SetDeactiveEyeGlow(VisibilityGatedComponent->IsCurrentlyVisible());
	}

	if (AMetropiaEnemyAIControllerBase* AIController = Cast<AMetropiaEnemyAIControllerBase>(GetController()))
	{
		AIController->ResetForReuse();
	}

	OnResetForReuse();
	ForceNetUpdate();
	OnEnemyActivated().Broadcast(this);
	return true;
}

void AMetropiaEnemyCharacterBase::OnRep_PooledIdle()
{
	if (bPooledIdle)
	{
		ApplyPooledIdleState(true);
		return;
	}

	// 사망 상태 복제가 이 값보다 늦게 도착해도 미니맵 등록과 연출이 막히지 않도록 로컬에서 먼저 되돌린다.
	if (IsValid(LifeStateComponent))
	{
		LifeStateComponent->ResetForReuse();
	}
	currentState = EEnemyState::Idle;
	if (IsValid(EnemyWidgetComponent))
	{
		// 속성 복제가 아직 안 왔을 수 있다. 연출을 멈추고 숨겨 두면 이후 체력 복제가 오는 대로 갱신된다.
		EnemyWidgetComponent->ResetForReuse();
	}
	RestoreVisualsForReuse();
	ApplyPooledIdleState(false);
	OnEnemyActivated().Broadcast(this);
}

void AMetropiaEnemyCharacterBase::LifeSpanExpired()
{
	// 풀 적은 사망 5초 뒤 파괴하지 않고 풀로 돌려보낸다.
	if (bPooledInstance && HasAuthority())
	{
		UMetropiaEnemyPoolSubsystem::ReleaseOrDestroy(this);
		return;
	}

	Super::LifeSpanExpired();
}

void AMetropiaEnemyCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// 콜라이더 오버랩 등록
	UCapsuleComponent* capsuleComponent = GetCapsuleComponent();
	if (capsuleComponent)
	{
		capsuleComponent->SetCollisionResponseToChannel(ECC_Projectile, ECR_Overlap);
	}

	check(AbilitySystemComponent);
	if (AbilitySetupComponent)
	{
		AbilitySetupComponent->InitializeCharacterAbilities(AbilitySystemComponent, this, this);
	}
	else
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}

	// 풀에서 다시 꺼낼 때 되돌릴 속성 기준값. 시작 GE가 적용된 직후 값이다. ( 261022 )
	CacheInitialAttributes();

	if (EnemyWidgetComponent)
	{
		EnemyWidgetComponent->InitializeView();
	}
	

	// 이 컴포넌트가 추가되기 전에 저장된 적 BP는 인스턴싱 때 포인터가 아키타입(BPGC_ARCH_FOR_CDO_...) 쪽
	// 컴포넌트를 가리킨 채로 남는다. 포인터는 유효해 보이지만 월드에 등록된 내 컴포넌트가 아니라서,
	// 사망 푸시가 엉뚱한 객체로 가고 아이콘이 뜨지 않는다.
	// FindComponentByClass는 이 액터가 실제로 소유한 컴포넌트를 주므로 직렬화 상태와 무관하다. ( 260728 )
	// InteractionIconComponent = FindComponentByClass<UMetropiaInteractionIconComponent>();

	// 이미 죽은 상태로 스폰되거나 배치된 시체를 위해 초기 상태를 반영한다. ( 260805 )
	OnRep_CurrentState();
	
	// 안광 메시 활성화 
	VisibilityGatedComponent->OnVisibilityChanged.AddDynamic(this, &AMetropiaEnemyCharacterBase::SetDeactiveEyeGlow);
	SetDeactiveEyeGlow(VisibilityGatedComponent->IsCurrentlyVisible());
	
	// 안광 메시에 사용할 DMI
	if (LeftEyeSphereComponent)
	{
		LeftEyeMaterialInstance =
			LeftEyeSphereComponent->CreateDynamicMaterialInstance(0);
	}

	if (RightEyeSphereComponent)
	{
		RightEyeMaterialInstance =
			RightEyeSphereComponent->CreateDynamicMaterialInstance(0);
	}	
	
	// 사망 연출에 사용할 머터리얼 모으기
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}

	const int32 MaterialCount = MeshComp->GetNumMaterials();

	for (int32 i = 0; i < MaterialCount; ++i)
	{
		UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(i);
		if (MID)
		{
			DeathMaterialInstances.Add(MID);

			// 풀에서 다시 꺼낼 때 디졸브를 되돌릴 기준값. DeathMaterialInstances와 같은 순서다. ( 261022 )
			float InitialDissolve = 0.f;
			MID->GetScalarParameterValue(TEXT("DissolveAmount"), InitialDissolve);
			InitialDissolveAmounts.Add(InitialDissolve);

			MID->SetScalarParameterValue(
				TEXT("Amount"),
				0.0f
			);
		}
	}
}

void AMetropiaEnemyCharacterBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMetropiaEnemyCharacterBase, currentState);
	DOREPLIFETIME(AMetropiaEnemyCharacterBase, bPooledIdle);
}

void AMetropiaEnemyCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	AAIController* AIController = Cast<AAIController>(GetController());

	if (Movement && AIController)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[%s] MoveStatus=%d Ground=%d Falling=%d MaxWalkSpeed=%.1f Speed=%.1f"),
			*GetName(),
			static_cast<int32>(AIController->GetMoveStatus()),
			Movement->IsMovingOnGround() ? 1 : 0,
			Movement->IsFalling() ? 1 : 0,
			Movement->MaxWalkSpeed,
			Movement->Velocity.Size()
		);
	}
}


UAbilitySystemComponent* AMetropiaEnemyCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMetropiaEnemyCharacterBase::SetMaxSpeed(float maxSpeed)
{
	GetCharacterMovement()->MaxWalkSpeed = maxSpeed;
}

EEnemyState AMetropiaEnemyCharacterBase::GetState() const
{
	return currentState;
}

/**
 * @brief 적의 현재 상태 (currentState)를 변경하는 setter 함수
 * @authors 이성호
 * @details blackBoard의 enum값인 CurrentState도 같이 갱신한다.
 * @param newState 새 상태
 */
void AMetropiaEnemyCharacterBase::SetState(EEnemyState newState)
{
	if (!HasAuthority())
	{
		return;
	}

	if (currentState == EEnemyState::Dead)
	{
		return;
	}

	if (currentState == newState)
	{
		return;
	}

	// Chase 차단이 켜져 있으면 추격 상태로 진입시키지 않는다.
	if (bBlockChase && newState == EEnemyState::Chase)
	{
		return;
	}

	AMetropiaEnemyAIControllerBase* controller = Cast<AMetropiaEnemyAIControllerBase>(GetController());
	if (!controller)
	{
		UE_LOG(LogTemp, Error, TEXT("AEnemyCharacterBase::SetState : Controller cannot be nullptr"));
		return;
	}

	UBlackboardComponent* bb = controller->GetBlackboardComponent();
	if (!bb)
	{
		UE_LOG(LogTemp, Warning, TEXT("AEnemyAIControllerBase::ProcessTargetForgotten : BlackBoard is empty"));
		return;
	}

	currentState = newState;

	// SetFocus 갱신
	if (newState == EEnemyState::Chase)
	{
		if (AActor* TargetActor = Cast<AActor>(bb->GetValueAsObject(controller->GetPlayerKeyName())))
		{
			controller->SetFocus(TargetActor);
		}
	}
	else
	{
		controller->ClearFocus(EAIFocusPriority::Gameplay);
	}

	// blackboard는 서버에서만 있고 클라이언트에는 존재하지 않음.
	bb->SetValueAsEnum("State", (uint8)newState);
	OnCurrentStateChange();
}

/**
 * @brief 두 TryAttack 오버로드가 공유하는 공격 가능 조건 검사.
 * @authors 이성호
 * @details 권한, 타깃/ASC 유효성, 상태(Attack), 사망, 스탯, 사거리, 쿨다운을 검사한다.
 *			해당 검사는 State가 Attack일 때 통과한다. ( 260519 : 이성호 )
 * @param targetActor 피격 엑터
 * @return 공격 가능하면 true
 */
bool AMetropiaEnemyCharacterBase::CanTryAttack(AActor* targetActor)
{
	if (!HasAuthority() || !IsValid(targetActor) || !AbilitySystemComponent)
	{
		return false;
	}

	if (currentState != EEnemyState::Attack)
	{
		return false;
	}

	if (IMetropiaCombatInterface::Execute_IsDead(this))
	{
		return false;
	}

	const UMetropiaEnemyStatsDataAsset* StatsData = GetStatsData();
	if (!StatsData)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaEnemyCharacterBase::TryAttack : StatsData is nullptr"));
		return false;
	}

	const FEnemyStats& EnemyStats = StatsData->EnemyStats;
	if (FVector::Dist2D(GetActorLocation(), targetActor->GetActorLocation()) > FMath::Square(EnemyStats.AttackRange))
	{
		return false;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - lastAttackTime < EnemyStats.AttackCooldown)
	{
		return false;
	}

	return true;
}

/**
 * @brief 위치 기반 TryAttack이 사용하는 공격 가능 조건 검사.
 * @details CanTryAttack과 동일하게 권한, 상태(Attack), 사망, 사거리, 쿨다운을 검사하되
 *			대상 액터 유효성 검사만 제외한다.
 * @param targetLocation 공격할 월드 좌표
 * @return 공격 가능하면 true
 */
bool AMetropiaEnemyCharacterBase::CanTryAttackLocation(const FVector& targetLocation)
{
	if (!HasAuthority() || !AbilitySystemComponent)
	{
		return false;
	}

	if (currentState != EEnemyState::Attack)
	{
		return false;
	}

	if (IMetropiaCombatInterface::Execute_IsDead(this))
	{
		return false;
	}

	const UMetropiaEnemyStatsDataAsset* StatsData = GetStatsData();
	if (!StatsData)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaEnemyCharacterBase::TryAttack(Location) : StatsData is nullptr"));
		return false;
	}

	const FEnemyStats& EnemyStats = StatsData->EnemyStats;
	if (FVector::DistSquared(GetActorLocation(), targetLocation) > FMath::Square(EnemyStats.AttackRange))
	{
		return false;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - lastAttackTime < EnemyStats.AttackCooldown)
	{
		return false;
	}

	return true;
}

/**
 * @brief 적 캐릭터가 실제로 공격하는 함수 (태그 오버로드)
 * @authors 이성호
 * @details Behavior Tree의 TryAttack Task 노드에서 실행된다.
 *			DynamicAbilityTags(입력 태그) 기준으로 스펙을 찾아 활성화한다.
 * @param targetActor 피격 엑터
 * @param attackTag 실행할 Startup Ability와 CombatComponent 몽타주를 찾는 태그
 * @return 성공여부
 */
bool AMetropiaEnemyCharacterBase::TryAttack(AActor* targetActor, const FGameplayTag& attackTag)
{
	if (!attackTag.IsValid() || !CanTryAttack(targetActor))
	{
		return false;
	}

	if (AbilitySystemComponent->TryActivateAbilityByTag(attackTag))
	{
		UE_LOG(LogTemp, Display, TEXT("AMetropiaEnemyCharacterBase::TryAttack Active Attack Ability [%s]"), *attackTag.ToString());
		lastAttackTime = GetWorld()->GetTimeSeconds();

		OnTryAttack();
		return true;
	}

	return false;
}

/**
 * @brief 적 캐릭터가 좌표를 대상으로 실제로 공격하는 함수 (위치 기반 오버로드)
 * @details 천장거미의 DropAttack BTTask에서 실행된다.
 * @param targetLocation 공격할 월드 좌표
 * @param attackTag 실행할 Startup Ability를 찾는 태그
 * @return 성공여부
 */
bool AMetropiaEnemyCharacterBase::TryAttack(const FVector& targetLocation, const FGameplayTag& attackTag)
{
	if (!attackTag.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT(" AMetropiaEnemyCharacterBase::TryAttack : attackTag is invaild"));
		return false;
	}

	if (!CanTryAttackLocation(targetLocation))
	{
		UE_LOG(LogTemp, Error, TEXT(" AMetropiaEnemyCharacterBase::TryAttack : Cant try attack at targetLocation"));
		return false;
	}

	if (AbilitySystemComponent->TryActivateAbilityByTag(attackTag))
	{
		UE_LOG(LogTemp, Display, TEXT("AMetropiaEnemyCharacterBase::TryAttack(Location) Active Attack Ability [%s]"), *attackTag.ToString());
		lastAttackTime = GetWorld()->GetTimeSeconds();

		OnTryAttack();

		return true;
	}

	return false;
}

/**
 * @brief FindAttackAbilityHandle로 찾은 SpecHandle을 직접 활성화하는 TryAttack 오버로드.
 * @details 태그 오버로드는 DynamicAbilityTags(입력 태그)로 스펙을 다시 찾지만,
 *			이 오버로드는 이미 확정된 핸들을 그대로 활성화하므로
 *			"찾은 어빌리티 == 실행되는 어빌리티"가 보장된다.
 *			SpecHandle은 Blueprint 비호환 타입이므로 UFUNCTION으로 노출하지 않는다.
 * @param targetActor 피격 엑터
 * @param attackAbilityHandle 활성화할 공격 Ability의 SpecHandle
 * @return 성공여부
 */
bool AMetropiaEnemyCharacterBase::TryAttack(AActor* targetActor, const FGameplayAbilitySpecHandle& attackAbilityHandle)
{
	if (!attackAbilityHandle.IsValid() )
	{
		UE_LOG(LogTemp, Error, TEXT(" AMetropiaEnemyCharacterBase::TryAttack : ability is invaild"));
		return false;
	}

	if (!CanTryAttack(targetActor))
	{
		UE_LOG(LogTemp, Error, TEXT(" AMetropiaEnemyCharacterBase::TryAttack : Cant try attack"));
		return false;
	}

	if (AbilitySystemComponent->TryActivateAbility(attackAbilityHandle))
	{
		UE_LOG(LogTemp, Display, TEXT("AMetropiaEnemyCharacterBase::TryAttack Active Attack Ability [Handle %s]"), *attackAbilityHandle.ToString());
		lastAttackTime = GetWorld()->GetTimeSeconds();

		OnTryAttack();

		return true;
	}

	return false;
}

void AMetropiaEnemyCharacterBase::BroadcastMontage(UAnimMontage* montage)
{
	AActor* owner = GetOwner();

	if (!owner || !owner->HasAuthority() || !montage)
	{
		return;
	}

	MulticastPlayAnimMontage(montage);
}

UMetropiaEnemyStatsDataAsset* AMetropiaEnemyCharacterBase::GetStatsData() const
{
	return AIData;
}

UMetropiaVisibilityGatedComponent* AMetropiaEnemyCharacterBase::GetVisibilityGatedComponent() const
{
	return VisibilityGatedComponent;
}

/**
 * @brief 입력 태그(StartupInputTag)로 활성화할 공격 Ability의 SpecHandle을 검색합니다.
 * @details 실제 활성화 경로(TryActivateAbilityByTag)와 동일한 선택 로직을 재사용하기 위해
 *			ASC의 FindActivatableAbilityHandleByInputTag에 위임한다.
 *			따라서 여기서 찾은 핸들은 TryActivate로 실행되는 스펙과 반드시 일치한다.
 * @param attackAbilityTag 어빌리티 검색에 사용할 입력 태그 (Ability의 StartupInputTag)
 * @param outAbilityHandle 검색 성공 시 선택된 어빌리티 스펙 핸들
 * @return 검색된 어빌리티 스펙 핸들이 유효하면 true, 그렇지 않으면 false
 * @author 이성호
 */
bool AMetropiaEnemyCharacterBase::FindAttackAbilityHandle(const FGameplayTag& attackAbilityTag, FGameplayAbilitySpecHandle& outAbilityHandle) const
{
	outAbilityHandle = FGameplayAbilitySpecHandle();

	if (!AbilitySystemComponent)
	{
		return false;
	}

	return AbilitySystemComponent->FindActivatableAbilityHandleByInputTag(attackAbilityTag, outAbilityHandle);
}

/**
 * @brief 다른 클라이언트에게 몽타주 실행요청을 한다.
 * @param montage 실행할 몽타주
 */
void AMetropiaEnemyCharacterBase::MulticastPlayAnimMontage_Implementation(UAnimMontage* montage)
{
	if (!montage || HasAuthority() || IsLocallyControlled())
	{
		return;
	}

	UAnimInstance* animInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if(!animInstance)
	{
			return;
	}

	// 실행 중이 아니면 실행
	if (!animInstance->Montage_IsPlaying(montage))
	{
		animInstance->Montage_Play(montage);
	}
}

TArray<FMontageTagContainer> AMetropiaEnemyCharacterBase::GetAttackMontages_Implementation()
{
	return CombatComponent ? CombatComponent->GetAttackMontages() : TArray<FMontageTagContainer>();
}

FMontageTagContainer AMetropiaEnemyCharacterBase::GetMontageTagContainersByTag_Implementation(
	const FGameplayTag& MontageTag)
{
	return CombatComponent ? CombatComponent->GetMontageTagContainerByTag(MontageTag) : FMontageTagContainer();
}

FVector AMetropiaEnemyCharacterBase::GetCombatSocketLocation_Implementation(const FGameplayTag& MontageTag)
{
	return CombatComponent ? CombatComponent->GetCombatSocketLocation(MontageTag) : FVector();
}

bool AMetropiaEnemyCharacterBase::IsDead_Implementation() const
{
	return LifeStateComponent && LifeStateComponent->IsDead();
}

void AMetropiaEnemyCharacterBase::StartDissolve()
{
	UE_LOG(LogTemp, Display, TEXT("[DissolveDebug] %s StartDissolve enter: bHasStartedDissolve=%d MIDCount=%d CurveKeys=%d NetMode=%d"),
		*GetName(), bHasStartedDissolve, DeathMaterialInstances.Num(),
		DissolveCurve.GetRichCurveConst() ? DissolveCurve.GetRichCurveConst()->GetNumKeys() : -1,
		static_cast<int32>(GetNetMode()));

	if (bHasStartedDissolve)
	{
		UE_LOG(LogTemp, Display, TEXT("[DissolveDebug] %s StartDissolve return: already started"), *GetName());
		return;
	}
	bHasStartedDissolve = true;

	for (UMaterialInstanceDynamic* MID : DeathMaterialInstances)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(TEXT("DissolveAmount"), 1.5f);
		}
	}

	const FRichCurve* Curve = DissolveCurve.GetRichCurveConst();
	if (!Curve || Curve->GetNumKeys() == 0 || !GetWorld())
	{
		UE_LOG(LogTemp, Display, TEXT("[DissolveDebug] %s StartDissolve return: no curve/keys/world (Curve=%d)"), *GetName(), Curve != nullptr);
		return;
	}

	DissolveStartTime = GetWorld()->GetTimeSeconds();
	GetWorldTimerManager().SetTimer(
		DissolveTimerHandle,
		this,
		&ThisClass::UpdateDissolve,
		0.02f,
		true);
}

float AMetropiaEnemyCharacterBase::GetDissolveDuration() const
{
	const FRichCurve* Curve = DissolveCurve.GetRichCurveConst();
	if (!Curve || Curve->GetNumKeys() == 0)
	{
		return -1.f;
	}

	float CurveStartTime = 0.0f;
	float CurveEndTime = 0.0f;
	Curve->GetTimeRange(CurveStartTime, CurveEndTime);
	return FMath::Max(CurveEndTime - CurveStartTime, 0.f);
}

void AMetropiaEnemyCharacterBase::ApplyDissolveLifeSpan()
{
	if (!HasAuthority() || !IsValid(LifeStateComponent) || !LifeStateComponent->IsDestroyOnDead())
	{
		return;
	}

	const float DissolveDuration = GetDissolveDuration();
	if (DissolveDuration < 0.f)
	{
		return; // 커브가 없으면 LifeStateComponent가 건 기존 수명을 그대로 둔다.
	}

	// SetLifeSpan(0)은 "수명 없음"이라 영원히 남는다. 길이와 여유가 모두 0이어도 0이 되지 않게 막는다.
	const float LifeSpan = FMath::Max(DissolveDuration + FMath::Max(DissolveRemoveMargin, 0.f), KINDA_SMALL_NUMBER);
	SetLifeSpan(LifeSpan);
}

void AMetropiaEnemyCharacterBase::UpdateDissolve()
{
	UWorld* World = GetWorld();
	const FRichCurve* Curve = DissolveCurve.GetRichCurveConst();
	if (!World || !Curve || Curve->GetNumKeys() == 0)
	{
		GetWorldTimerManager().ClearTimer(DissolveTimerHandle);
		return;
	}

	float CurveStartTime = 0.0f;
	float CurveEndTime = 0.0f;
	Curve->GetTimeRange(CurveStartTime, CurveEndTime);

	const float ElapsedTime = World->GetTimeSeconds() - DissolveStartTime;
	const float CurveTime = FMath::Clamp(CurveStartTime + ElapsedTime, CurveStartTime, CurveEndTime);
	const float DissolveAmount = Curve->Eval(CurveTime);

	UE_LOG(LogTemp, Display, TEXT("[DissolveDebug] %s DissolveAmount=%.3f"), *GetName(), DissolveAmount);

	for (UMaterialInstanceDynamic* MID : DeathMaterialInstances)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(TEXT("DissolveAmount"), DissolveAmount);
		}
	}

	if (ElapsedTime >= CurveEndTime - CurveStartTime)
	{
		GetWorldTimerManager().ClearTimer(DissolveTimerHandle);
	}
}

void AMetropiaEnemyCharacterBase::Die_Implementation(AActor* SourceActor)
{
	UE_LOG(LogTemp, Display, TEXT("[DissolveDebug] %s Die_Implementation: LifeState=%d WasDead=%d Pooled=%d"),
		*GetName(), IsValid(LifeStateComponent), LifeStateComponent ? LifeStateComponent->IsDead() : false, bPooledInstance);

	ResetHitKnockBackDamage();
	IncomingHitDamage = 0.f;
	if (LifeStateComponent)
	{
		const bool bWasDead = LifeStateComponent->IsDead();
		EnemyWidgetComponent->HiddenWidget();

		if (VisibilityGatedComponent)
		{
			VisibilityGatedComponent->bManageWidgetVisibility = false; // 사망 시 체력바 안보이게 visibility 설정
		}
		LifeStateComponent->Die();
		if (!bWasDead)
		{
			// Die()가 건 5초 고정 수명을 디졸브 길이 + 여유로 바꿔, 디졸브가 끝난 뒤에 제거되게 한다.
			ApplyDissolveLifeSpan();

			if (!bSkipDropOnDead)
			{
				SetRandomDropOnDead();
			}
			NotifyQuestKilledByPlayer(SourceActor);
			NotifyKillCountByPlayer(SourceActor);
			GetWorldTimerManager().SetTimer(
				CapsuleLocationSyncTimerHandle,
				this,
				&ThisClass::SyncCapsuleLocationToMesh,
				CapsuleLocationSyncDelay,
				false);
		}

		SetState(EEnemyState::Dead);
		if (AMetropiaEnemyAIControllerBase* AIController = Cast<AMetropiaEnemyAIControllerBase>(GetController()))
		{
			AIController->StopAILogic();
		}
		// 히트스톱이 걸린 채로 죽으면 래그돌이 느린 배속으로 쓰러진다. 사망 연출 전에 되돌린다. ( 260908 : KAN-590 )
		if (IsValid(HitStopComponent))
		{
			HitStopComponent->CancelHitStop();
		}
		RestoreHitOverlay();

		SetMeshCollisionOnDead();
		KnockBackToAttacker(SourceActor);
		
		GetVisibilityGatedComponent()->OnVisibilityChanged.RemoveDynamic(this, &ThisClass::SetDeactiveEyeGlow);
		SetDeactiveEyeGlow(true);
		StartDissolve();
		
		OnDead.Broadcast();
	}
}

void AMetropiaEnemyCharacterBase::SetChaseBlocked(bool bBlocked)
{
	bBlockChase = bBlocked;
}

FGameplayTag AMetropiaEnemyCharacterBase::GetMonsterTag() const
{
	return GetClass()->GetDefaultObject<AMetropiaEnemyCharacterBase>()->MonsterTag;
}

void AMetropiaEnemyCharacterBase::NotifyQuestKilledByPlayer(const AActor* SourceActor) const
{
	const APawn* SourcePawn = Cast<APawn>(SourceActor);
	if (IsValid(SourcePawn) && SourcePawn->IsPlayerControlled())
	{
		UMetropiaQuestFunctionLibrary::NotifyMonsterKilled(this, GetMonsterTag());
	}
}

void AMetropiaEnemyCharacterBase::NotifyKillCountByPlayer(const AActor* SourceActor) const
{
	const APawn* SourcePawn = Cast<APawn>(SourceActor);
	if (!IsValid(SourcePawn) || !SourcePawn->IsPlayerControlled())
	{
		return;
	}

	if (AMetropiaDungeonGameMode* GameMode = GetWorld()->GetAuthGameMode<AMetropiaDungeonGameMode>())
	{
		GameMode->AddKillCount();
	}
}

/**
 * @brief 아이템 드랍 없이 사망시킨다.
 * @details bSkipDropOnDead를 Die 호출 동안만 켠다. 하위 클래스의 Die_Implementation이 일찍 반환해도
 *          플래그가 남지 않도록 호출 직후 항상 되돌린다.
 */
void AMetropiaEnemyCharacterBase::DieWithoutDrop(AActor* SourceActor)
{
	bSkipDropOnDead = true;
	IMetropiaCombatInterface::Execute_Die(this, SourceActor);
	bSkipDropOnDead = false;
}

void AMetropiaEnemyCharacterBase::OnHit_Implementation(AActor* SourceActor, AActor* TargetActor)
{
	const float Damage = IncomingHitDamage;
	IncomingHitDamage = 0.f;
	if (!HasAuthority() || !IsValid(SourceActor))
	{
		return;
	}

	// Hurt로 바꾸기 전 상태를 기억해 둔다. 공중 넉백이 끝나면 이 상태로 돌아간다. ( 260929 : KAN-799 )
	const EEnemyState StateBeforeHit = GetState();

	if (AMetropiaEnemyAIControllerBase* aiController = Cast<AMetropiaEnemyAIControllerBase>(GetController()))
	{
		if (UBlackboardComponent* blackBoard = aiController->GetBlackboardComponent())
		{
			blackBoard->SetValueAsVector("TargetPosition", SourceActor->GetActorLocation());
		}

		// bBlockHurtState가 켜진 적은 맞아도 현재 상태를 유지한다.
		if (!bBlockHurtState)
		{
			SetState(EEnemyState::Hurt);
		}
	}

	// 상태 전이만으로는 맞는 느낌이 나지 않아 물리적 반응을 함께 준다. ( 260908 : KAN-590 )
	if (IsValid(HitStopComponent))
	{
		HitStopComponent->TriggerHitStop();
	}

	// 피격 연출은 매번 유지하고 누적 대미지 기준을 충족한 공격에만 넉백을 적용한다.
	if (AccumulateHitKnockBackDamage(Damage))
	{
		// RPG/수류탄은 제자리에서 밀리는 대신 공중으로 떠서 날아간다. 이미 떠 있는 중이면 처음 상태를 유지한다.
		if (!bInAirKnockBack)
		{
			StateBeforeAirKnockBack = StateBeforeHit;
		}
		if (!TryLaunchAirKnockBack(SourceActor))
		{
			LaunchKnockBackFromAttacker(SourceActor);
		}
	}
	MulticastPlayHitOverlay();
}

bool AMetropiaEnemyCharacterBase::AccumulateHitKnockBackDamage(float Damage)
{
	if (Damage <= 0.f || !FMath::IsFinite(Damage))
	{
		return false;
	}

	AccumulatedHitKnockBackDamage += Damage;
	if (AccumulatedHitKnockBackDamage >= HitKnockBackDamageThreshold)
	{
		ResetHitKnockBackDamage();
		return true;
	}

	GetWorldTimerManager().SetTimer(HitKnockBackDamageResetTimerHandle, this,
		&ThisClass::ResetHitKnockBackDamage, FMath::Max(0.01f, HitKnockBackDamageResetDelay), false);
	return false;
}

void AMetropiaEnemyCharacterBase::ResetHitKnockBackDamage()
{
	GetWorldTimerManager().ClearTimer(HitKnockBackDamageResetTimerHandle);
	AccumulatedHitKnockBackDamage = 0.f;
}

void AMetropiaEnemyCharacterBase::MulticastPlayHitOverlay_Implementation()
{
	if (GetNetMode() == NM_DedicatedServer || !IsValid(HitOverlayMaterial) || !GetWorld())
	{
		return;
	}

	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return;
	}

	if (!bHitOverlayActive)
	{
		PreviousHitOverlayMaterial = MeshComponent->GetOverlayMaterial();
		bHitOverlayActive = true;
	}

	MeshComponent->SetOverlayMaterial(HitOverlayMaterial.Get());
	GetWorldTimerManager().SetTimer(HitOverlayTimerHandle, this,
		&ThisClass::RestoreHitOverlay, FMath::Max(0.01f, HitOverlayDuration), false);
}

void AMetropiaEnemyCharacterBase::RestoreHitOverlay()
{
	GetWorldTimerManager().ClearTimer(HitOverlayTimerHandle);
	if (!bHitOverlayActive)
	{
		return;
	}

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		if (MeshComponent->GetOverlayMaterial() == HitOverlayMaterial.Get())
		{
			MeshComponent->SetOverlayMaterial(PreviousHitOverlayMaterial.Get());
		}
	}

	PreviousHitOverlayMaterial = nullptr;
	bHitOverlayActive = false;
}

bool AMetropiaEnemyCharacterBase::IsInvulnerable_Implementation() const
{
	return bIsInvulnerable;
}

void AMetropiaEnemyCharacterBase::SetInvulnerable(bool bNewInvulnerable)
{
	bIsInvulnerable = bNewInvulnerable;
}

bool AMetropiaEnemyCharacterBase::CanBleed_Implementation() const
{
	return bCanBleed;
}

/**
 * @brief 사망 시 호출되는 콜라이더 설정 함수
 * @author 이성호
 * @details 플레이어가 클릭할 수 있게 itemTrace로 변경한다.
 */
void AMetropiaEnemyCharacterBase::SetMeshCollisionOnDead()
{
	if (USkeletalMeshComponent* meshComp = GetMesh())
	{
		meshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		meshComp->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	}
}

/**
 * @brief 사망 시 아이템 랜덤 드롭 설정하는 함수
 * @author 이성호
 */
void AMetropiaEnemyCharacterBase::SetRandomDropOnDead()
{
	if (!HasAuthority() || !IsValid(InventoryComponent))
	{
		if (!IsValid(InventoryComponent))
		{
			UE_LOG(LogTemp, Error, TEXT("AMetropiaEnemyCharacterBase::SetRandomDropOnDead : inventory component is nullptr"));
		}
		return;
	}
	
	// 1) 드롭 확률 판정: 아이템별로 실제로 떨어뜨릴 개수를 정한다.
	TArray<TPair<UInv_InventoryItem*, int32>> DropItems;
	for (UInv_InventoryItem* Item : InventoryComponent->GetAllItems())
	{
		const FInv_ItemDropRateFragment* DropFragment = GetFragment<FInv_ItemDropRateFragment>(Item, FragmentTags::ItemDropRateFragment);
		if (!IsValid(Item) || !DropFragment)
		{
			continue;
		}

		const float RandValue = FMath::RandRange(0.0f, 100.f);
		float RateSum = 0.f; // 최대 확률로 사용할 합
		int32 TargetItemCount = 0;
		for (const FDropItemTable& TableElement : DropFragment->GetItemTable())
		{
			if (TableElement.ItemDropRate <= 0.f)
			{
				continue;
			}

			RateSum += TableElement.ItemDropRate;
			if (RandValue < RateSum)
			{
				TargetItemCount = TableElement.ItemCount;
				break;
			}
		}

		if (TargetItemCount > 0)
		{
			DropItems.Emplace(Item, TargetItemCount);
		}
	}

	if (DropItems.IsEmpty())
	{
		return;
	}

	// 2) 사망 시 주머니는 하나만 생성한다.
	AMetropiaLootableActor* Pouch = CreateLootableActor();
	UInv_InventoryComponent* PouchInventory = IsValid(Pouch) ? Pouch->GetInventoryComponent() : nullptr;
	if (!IsValid(PouchInventory))
	{
		return;
	}

	// 3) 아이템을 주머니로 옮긴다. 스택 가능 아이템은 같은 종류의 스택에 수량이 합쳐진다.
	for (const TPair<UInv_InventoryItem*, int32>& Drop : DropItems)
	{
		UInv_InventoryItem* Item = Drop.Key;
		if (Item->IsStackable())
		{
			// 떨어뜨릴 수량만 남기고 한 번에 합친다.
			const int32 DropCount = FMath::Clamp(Drop.Value, 1, FMath::Max(1, Item->GetTotalStackCount()));
			Item->SetTotalStackCount(DropCount);
			if (FInv_StackableFragment* StackFragment = Item->GetItemManifestMutable().GetFragmentOfTypeMutable<FInv_StackableFragment>())
			{
				StackFragment->SetStackCount(DropCount);
			}
			PouchInventory->Server_TransferItemIntoStacks(InventoryComponent, Item);
		}
		else
		{
			PouchInventory->Server_TransferItemBetweenInventories(InventoryComponent, PouchInventory, Item, 1);
		}
	}
}

void AMetropiaEnemyCharacterBase::OnTryAttack()
{
	// 공격 시 실행할 내용
}

void AMetropiaEnemyCharacterBase::KnockBackToAttacker(AActor* Actor)
{
	// 자폭 등 공격자 없이 죽는 경로가 있다.
	if (!IsValid(Actor))
	{
		return;
	}

	FVector PushDir =  GetActorLocation() - Actor->GetActorLocation();
	USkeletalMeshComponent* SkeletalMesh = GetMesh();
	if (!SkeletalMesh)
	{
		return;
	}

	// 넉백 세기는 무기마다 다르게 준다. 무기에 값이 없으면 몬스터 기본값. ( 260929 : KAN-799 )
	const float Power = ResolveDeathKnockBackPower(IncomingWeaponKnockBackPower, KnockBackPower);

	if (!IncomingAirKnockBack.bEnabled)
	{
		SkeletalMesh->AddImpulse(PushDir.GetSafeNormal() * Power, NAME_None, true);
		return;
	}

	// RPG/수류탄으로 죽으면 위로 솟구치며 빙글빙글 돈다. 회전축은 날아가는 방향의 옆축이라 앞구르기처럼 돈다.
	const FVector Impulse = CalculateDeathImpulse(GetActorLocation(), Actor->GetActorLocation(), Power, IncomingAirKnockBack);
	SkeletalMesh->AddImpulse(Impulse, NAME_None, true);

	const FVector FlatDir = FVector(Impulse.X, Impulse.Y, 0.f).GetSafeNormal();
	const FVector SpinAxis = FVector::CrossProduct(FVector::UpVector, FlatDir);
	if (!SpinAxis.IsNearlyZero() && IncomingAirKnockBack.DeathSpinSpeed > 0.f)
	{
		// 루트 본 하나에만 회전을 주면 나머지 본에 묶여 거의 돌지 않는다. 모든 본에 같은 회전을 더한다.
		SkeletalMesh->SetAllPhysicsAngularVelocityInDegrees(SpinAxis * IncomingAirKnockBack.DeathSpinSpeed, true);
	}
}

float AMetropiaEnemyCharacterBase::ResolveDeathKnockBackPower(float WeaponKnockBackPower, float DefaultKnockBackPower)
{
	return WeaponKnockBackPower > 0.f ? WeaponKnockBackPower : DefaultKnockBackPower;
}

void AMetropiaEnemyCharacterBase::SetIncomingKnockBack(float InWeaponKnockBackPower, const FMetropiaAirKnockBack& InAirKnockBack, float InDamage)
{
	IncomingHitDamage = InDamage;
	IncomingWeaponKnockBackPower = InWeaponKnockBackPower;
	IncomingAirKnockBack = InAirKnockBack;
}

FVector AMetropiaEnemyCharacterBase::CalculateAirLaunchVelocity(
	const FVector& SelfLocation,
	const FVector& AttackerLocation,
	const FMetropiaAirKnockBack& AirKnockBack)
{
	// 수평은 기존 넉백과 같은 방향(공격자 반대 = 발사 방향)으로, 위쪽은 따로 더한다.
	FVector Velocity = CalculateKnockBackVelocity(SelfLocation, AttackerLocation, AirKnockBack.HorizontalSpeed);
	Velocity.Z = AirKnockBack.VerticalSpeed;
	return Velocity;
}

FVector AMetropiaEnemyCharacterBase::CalculateDeathImpulse(
	const FVector& SelfLocation,
	const FVector& AttackerLocation,
	float Power,
	const FMetropiaAirKnockBack& AirKnockBack)
{
	FVector Impulse = CalculateKnockBackVelocity(SelfLocation, AttackerLocation, Power);
	if (AirKnockBack.bEnabled)
	{
		Impulse.Z = Power * AirKnockBack.DeathUpRatio;
	}
	return Impulse;
}

bool AMetropiaEnemyCharacterBase::TryLaunchAirKnockBack(AActor* Attacker)
{
	if (!IncomingAirKnockBack.bEnabled || !IsValid(Attacker))
	{
		return false;
	}

	// 비행형(박쥐, 벌)이나 천장 거미처럼 땅을 걷지 않는 적은 띄우면 걷는 상태로 떨어져 버린다. 기존 넉백을 쓴다.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement || (!Movement->IsMovingOnGround() && !bInAirKnockBack))
	{
		return false;
	}

	const FVector LaunchVelocity = CalculateAirLaunchVelocity(GetActorLocation(), Attacker->GetActorLocation(), IncomingAirKnockBack);

	// 떠 있는 동안에는 AI가 움직이거나 공격하지 않는다. 착지하면 Landed에서 다시 켠다.
	if (AMetropiaEnemyAIControllerBase* AIController = Cast<AMetropiaEnemyAIControllerBase>(GetController()))
	{
		AIController->StopMovement();
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->PauseLogic(TEXT("AirKnockBack"));
		}
	}

	bInAirKnockBack = true;
	LaunchCharacter(LaunchVelocity, true, true);

	GetWorldTimerManager().SetTimer(AirKnockBackTimeoutHandle, this, &ThisClass::EndAirKnockBack, AirKnockBackTimeout, false);
	return true;
}

void AMetropiaEnemyCharacterBase::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	if (bInAirKnockBack)
	{
		EndAirKnockBack();
	}
}

void AMetropiaEnemyCharacterBase::EndAirKnockBack()
{
	GetWorldTimerManager().ClearTimer(AirKnockBackTimeoutHandle);
	if (!bInAirKnockBack)
	{
		return;
	}
	bInAirKnockBack = false;

	// 공중에서 죽었으면 사망 처리가 AI를 이미 멈췄다. 되살리지 않는다.
	if (IsDead_Implementation())
	{
		return;
	}

	AMetropiaEnemyAIControllerBase* AIController = Cast<AMetropiaEnemyAIControllerBase>(GetController());
	if (!AIController)
	{
		return;
	}

	// 착지 즉시 맞기 전 상태로 돌아간다. 별도 회복(Recover) 상태는 거치지 않는다.
	// 맞기 전이 Hurt/Recover였거나 공격 중이었으면, 대상을 알고 있을 때는 추적으로 돌린다.
	EEnemyState RestoreState = StateBeforeAirKnockBack;
	if (RestoreState == EEnemyState::Hurt || RestoreState == EEnemyState::Recover || RestoreState == EEnemyState::Attack)
	{
		const UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent();
		const bool bHasTarget = Blackboard && Blackboard->GetValueAsObject(AIController->GetPlayerKeyName());
		RestoreState = bHasTarget ? EEnemyState::Chase : EEnemyState::Idle;
	}
	SetState(RestoreState); // 블랙보드 State도 같이 갱신된다.

	if (UBrainComponent* Brain = AIController->GetBrainComponent())
	{
		Brain->ResumeLogic(TEXT("AirKnockBack"));
	}
}

void AMetropiaEnemyCharacterBase::SyncCapsuleLocationToMesh()
{
	USkeletalMeshComponent* SkeletalMesh = GetMesh();
	if (!IsValid(SkeletalMesh))
	{
		return;
	}

	const FVector MeshCenter = SkeletalMesh->Bounds.Origin;

	FVector NewActorLocation = GetActorLocation();
	NewActorLocation.X = MeshCenter.X;
	NewActorLocation.Y = MeshCenter.Y;

	// 스켈레탈 메시는 래그돌이 되어도 캡슐에 붙은 채로 남는다(엔진이 bPreserveExistingAttachment로 시뮬레이션을 켠다).
	// 붙은 채로 캡슐을 옮기면 메시가 (메시 - 캡슐) 거리만큼 한 번 더 끌려가 한 프레임 튄다.
	// 월드 변환을 유지한 채 먼저 떼고 옮긴다. 풀 재사용 때는 RestoreVisualsForReuse가 다시 붙인다.
	if (SkeletalMesh->GetAttachParent())
	{
		SkeletalMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	}

	SetActorLocation(NewActorLocation);
}

void AMetropiaEnemyCharacterBase::UpdateEyeGlowDirection()
{
	const FVector Forward = GetActorForwardVector();

	const FLinearColor ForwardColor(
		Forward.X,
		Forward.Y,
		Forward.Z,
		0.0f
	);

	if (LeftEyeMaterialInstance)
	{
		LeftEyeMaterialInstance->SetVectorParameterValue(
			TEXT("ForwardDirection"),
			ForwardColor
		);
	}

	if (RightEyeMaterialInstance)
	{
		RightEyeMaterialInstance->SetVectorParameterValue(
			TEXT("ForwardDirection"),
			ForwardColor
		);
	}
}

/**
 * @brief 눈을 비활성화 할껀지 설정하는 함수
 * @author 이성호
 * @details  UMetropiaVisibilityGatedComponent 에서 사용하기 위한 함수로 
 *			 시야에서 벗어나면 활성화되어 눈이 빛나게한다.
 */
void AMetropiaEnemyCharacterBase::SetDeactiveEyeGlow(bool bIsVisible)
{
	if (!LeftEyeSphereComponent || !RightEyeSphereComponent)
	{
		return;
	}
	
	// 보여야할 때는 반대 상황(플레이어 시야각 밖에 있을 때)이라서 이해를 위해 변수 선언
	const bool bShowEyeGlow = !IsDead_Implementation() && !bIsVisible; 

	LeftEyeSphereComponent->SetVisibility(bShowEyeGlow);
	RightEyeSphereComponent->SetVisibility(bShowEyeGlow);
}

AMetropiaLootableActor* AMetropiaEnemyCharacterBase::CreateLootableActor()
{
	UWorld* World = GetWorld();
	if (!World || !LootableActorClass)
	{
		return nullptr;
	}

	const FVector TraceStart = GetActorLocation();
	const FVector TraceEnd = TraceStart - FVector(0.f, 0.f, 1000.f);

	FHitResult HitResult;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bHit = World->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);

	FVector SpawnLocation = GetActorLocation();

	if (bHit)
	{
		SpawnLocation = HitResult.ImpactPoint;
	}
	else
	{
		// 바닥을 찾지 못했을 경우 기존 방식으로 fallback
		SpawnLocation.Z -= 90.f;
	}

	const FRotator SpawnRotation = GetActorRotation();

	return World->SpawnActor<AMetropiaLootableActor>(
		LootableActorClass,
		SpawnLocation,
		SpawnRotation
	);
}

FVector AMetropiaEnemyCharacterBase::CalculateKnockBackVelocity(
	const FVector& SelfLocation,
	const FVector& AttackerLocation,
	float Power)
{
	if (Power <= 0.f)
	{
		return FVector::ZeroVector;
	}

	// 수직 성분을 그대로 두면 맞을 때마다 적이 하늘로 뜬다. 수평으로만 민다.
	FVector PushDir = SelfLocation - AttackerLocation;
	PushDir.Z = 0.f;

	if (PushDir.IsNearlyZero())
	{
		return FVector::ZeroVector;
	}

	return PushDir.GetSafeNormal() * Power;
}

void AMetropiaEnemyCharacterBase::LaunchKnockBackFromAttacker(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}

	const FVector LaunchVelocity =
		CalculateKnockBackVelocity(GetActorLocation(), Actor->GetActorLocation(), HitKnockBackPower);

	if (LaunchVelocity.IsNearlyZero())
	{
		return;
	}

	// bZOverride=false로 두어 낙하 중이던 속도는 보존한다.
	LaunchCharacter(LaunchVelocity, true, false);
}

void AMetropiaEnemyCharacterBase::OnRep_CurrentState()
{
	// note : 뭘 추가할 수 있을지 모르겠음. 상태 전이에 따른 값 변화 같은걸 여기에 추가해야하나
	// 시각정 청각적 연출?
	// 시각적 상호작용 위젯 추가 (성근 : 260805)
	
	//if (currentState == EEnemyState::Dead && InteractionIconComponent)
	//{
	//	InteractionIconComponent->SetInteractionAvailable(true);
	//}
}

/**
 * @brief 서버에서 OnRep_CurrentState를 실행하기 윈함 함수
 * @author 이성호
 */
void AMetropiaEnemyCharacterBase::OnCurrentStateChange()
{
	OnRep_CurrentState();
}

void AMetropiaEnemyCharacterBase::DrawAttackRangeDebug() const
{
#if WITH_EDITOR

	const UMetropiaEnemyStatsDataAsset* StatsData = GetStatsData();
	if (!StatsData)
	{
		return;
	}

	DrawDebugSphere(
		GetWorld(),
		GetActorLocation(),
		StatsData->EnemyStats.AttackRange,
		24,
		FColor::Red,
		false,
		0.f,
		0,
		2.f
	);

#endif
}
