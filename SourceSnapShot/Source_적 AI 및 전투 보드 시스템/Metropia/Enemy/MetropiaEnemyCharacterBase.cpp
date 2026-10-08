#include "MetropiaEnemyCharacterBase.h"

#include "Metropia/Vision/MetropiaVisibilityGatedComponent.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyWidgetComponent.h"
#include "Metropia/Components/GAS/MetropiaAbilitySetupComponent.h"
#include "Metropia/Components/GAS/MetropiaCombatComponent.h"
#include "Metropia/Components/GAS/MetropiaLifeStateComponent.h"
#include "Net/UnrealNetwork.h"

AMetropiaEnemyCharacterBase::AMetropiaEnemyCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;
	
	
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
	InventoryComponent = CreateDefaultSubobject<UInv_InventoryComponent>("InventoryComponent");
	VisibilityGatedComponent = CreateDefaultSubobject<UMetropiaVisibilityGatedComponent>("VisibilityGatedComponent");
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
	
	if (EnemyWidgetComponent)
	{
		EnemyWidgetComponent->InitializeView();
	}
}

void AMetropiaEnemyCharacterBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AMetropiaEnemyCharacterBase, currentState);
}

void AMetropiaEnemyCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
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

		return true;
	}

	return false;
}

bool AMetropiaEnemyCharacterBase::TryAttack(AActor* targetActor, const FGameplayAbilitySpecHandle& attackAbilityHandle)
{
	if (!attackAbilityHandle.IsValid() || !CanTryAttack(targetActor))
	{
		return false;
	}

	if (AbilitySystemComponent->TryActivateAbility(attackAbilityHandle))
	{
		UE_LOG(LogTemp, Display, TEXT("AMetropiaEnemyCharacterBase::TryAttack Active Attack Ability [Handle %s]"), *attackAbilityHandle.ToString());
		lastAttackTime = GetWorld()->GetTimeSeconds();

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

void AMetropiaEnemyCharacterBase::Die_Implementation()
{
	if (LifeStateComponent)
	{
		const bool bWasDead = LifeStateComponent->IsDead();
		EnemyWidgetComponent->HiddenWidget();
		if (VisibilityGatedComponent)
		{
			// Stop the visibility gating component from re-showing the health bar once
			// dead, without freezing the corpse's mesh visibility (mesh should keep
			// respecting player LOS/distance normally even after death).
			VisibilityGatedComponent->bManageWidgetVisibility = false;
		}
		LifeStateComponent->Die();
		if (!bWasDead)
		{
			SetRandomDropOnDead();
		}
		
		SetState(EEnemyState::Dead);
		if (AMetropiaEnemyAIControllerBase* AIController = Cast<AMetropiaEnemyAIControllerBase>(GetController()))
		{
			AIController->StopAILogicOnDeath();
		}
		SetMeshCollisionOnDead();
	}
}

void AMetropiaEnemyCharacterBase::OnHit_Implementation(AActor* SourceActor, AActor* TargetActor)
{
	if (!HasAuthority() || !IsValid(SourceActor))
	{
		return;
	}

	if (AMetropiaEnemyAIControllerBase* aiController = Cast<AMetropiaEnemyAIControllerBase>(GetController()))
	{
		if (UBlackboardComponent* blackBoard = aiController->GetBlackboardComponent())
		{
			blackBoard->SetValueAsVector("TargetPosition", SourceActor->GetActorLocation());
		}
		
		SetState(EEnemyState::Hurt);
	}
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

	if (FMath::RandBool())
	{
		InventoryComponent->ClearAllItems();
	}
}

void AMetropiaEnemyCharacterBase::OnRep_CurrentState()
{
	// note : 뭘 추가할 수 있을지 모르겠음. 상태 전이에 따른 값 변화 같은걸 여기에 추가해야하나
	// 시각정 청각적 연출?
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
