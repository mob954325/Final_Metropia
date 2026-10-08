#include "MetropiaEnemySkillAttack.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Metropia/Components/Character/MetropiaJustDodgeComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

// 판정 구를 눈으로 보고 SkillRadius를 나이아가라 연출 크기와 맞춘다.
// 켜기: `Metropia.EnemySkill.Debug 1`  /  끄기: `Metropia.EnemySkill.Debug 0`
static TAutoConsoleVariable<int32> CVarMetropiaEnemySkillDebug(
	TEXT("Metropia.EnemySkill.Debug"),
	0,
	TEXT("1이면 적 스킬의 히트체크 구를 그린다. 0이면 끈다."),
	ECVF_Cheat);

UMetropiaEnemySkillAttack::UMetropiaEnemySkillAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	// 3번 키. GA_BulletRain이 InputTag_2를 쓰는 것과 같은 방식이다. (KAN-729/KAN-743)
	StartupInputTag = FMetropiaGameplayTags::Get().InputTag_3;

	// 시전 중에는 캐릭터가 마우스를 따라 돌지 않는다(UMetropiaCombatMouseChasing).
	// 폭발 이펙트가 메시에 붙어 있고 판정도 시전자 전방 기준이라, 도중에 돌면 연출과 판정이 같이 돌아간다.
	ActivationOwnedTags.AddTag(FMetropiaGameplayTags::Get().State_SkillCasting);

	// 스킬 데미지는 장착한 총의 AttackPower가 아니라 이 GA의 Damage 값으로만 정한다.
	bUseEquippedWeaponAttackPower = false;
}

void UMetropiaEnemySkillAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!IsValid(AvatarActor) || !AvatarActor->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ACharacter* AvatarCharacter = Cast<ACharacter>(AvatarActor);
	if (!IsValid(AvatarCharacter))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAnimInstance* AnimInstance = AvatarCharacter->GetMesh() ? AvatarCharacter->GetMesh()->GetAnimInstance() : nullptr;
	if (!IsValid(AnimInstance))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// StartupInputTag(InputTag.3)는 "이 어빌리티를 켜는 입력"이지 몽타주 태그가 아니다.
	// EnemyMeleeAttack처럼 StartupInputTag로 되돌리면 안 된다. AttackMontageTag가 곧 유일한 값이다.
	if (!AttackMontageTag.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaEnemySkillAttack::ActivateAbility AttackMontageTag가 비어 있다"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FMontageTagContainer MontageTagContainer =
		IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(AvatarActor, AttackMontageTag);
	if (!IsValid(MontageTagContainer.Montage))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaEnemySkillAttack::ActivateAbility Montage not found for tag [%s]"), *AttackMontageTag.ToString());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UnbindMontageDelegates();

	const float PlayResult = AnimInstance->Montage_Play(MontageTagContainer.Montage);
	if (PlayResult <= 0.f)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CurrentAnimInstance = AnimInstance;
	CurrentMontage = MontageTagContainer.Montage;
	if (FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(MontageTagContainer.Montage))
	{
		CurrentMontageInstanceID = MontageInstance->GetInstanceID();
	}
	else
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (AMetropiaEnemyCharacterBase* EnemyCharacter = Cast<AMetropiaEnemyCharacterBase>(AvatarCharacter))
	{
		EnemyCharacter->BroadcastMontage(MontageTagContainer.Montage);
	}

	BindMontageDelegates(AnimInstance);

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::OnAttackMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, MontageTagContainer.Montage);
}

void UMetropiaEnemySkillAttack::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	UnbindMontageDelegates();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UAnimMontage* UMetropiaEnemySkillAttack::GetMontage()
{
	return CurrentMontage.Get();
}

FGameplayTag UMetropiaEnemySkillAttack::GetMontageTag()
{
	return AttackMontageTag;
}

void UMetropiaEnemySkillAttack::PerformHitCheck()
{
	PerformHitCheckAt(ForwardOffset, SkillRadius);
}

void UMetropiaEnemySkillAttack::PerformHitCheckAt(float InForwardOffset, float InRadius)
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!Avatar || !World || !Avatar->HasAuthority() || !Avatar->Implements<UMetropiaCombatInterface>())
	{
		return;
	}

	const FVector HitOrigin = Avatar->GetActorLocation() + Avatar->GetActorForwardVector() * InForwardOffset;

	if (CVarMetropiaEnemySkillDebug.GetValueOnGameThread() != 0)
	{
		DrawDebugSphere(World, HitOrigin, InRadius, 24, FColor::Orange, false, 1.5f, 0, 2.f);
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaEnemySkillHitCheck), false);
	QueryParams.AddIgnoredActor(Avatar);

	const FCollisionShape HitShape = FCollisionShape::MakeSphere(InRadius);
	if (!World->OverlapMultiByObjectType(Overlaps, HitOrigin, FQuat::Identity, ObjectQueryParams, HitShape, QueryParams))
	{
		return;
	}

	TSet<AActor*> DamagedActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* HitActor = Overlap.GetActor();
		if (!IsValid(HitActor) || HitActor == Avatar || DamagedActors.Contains(HitActor))
		{
			continue;
		}

		// 같은 편끼리는 때리지 않는다. 이 스킬은 플레이어와 적 양쪽에서 다 쓸 수 있어서
		// UMetropiaEnemyMeleeAttack처럼 "적이면 무조건 제외"를 하면 안 된다. 그러면 플레이어가
		// 써도 정작 적을 못 때린다. 시전자와 같은 편(둘 다 적, 또는 둘 다 적이 아님)이면 뺀다.
		const bool bAvatarIsEnemy = Avatar->IsA<AMetropiaEnemyCharacterBase>();
		const bool bTargetIsEnemy = HitActor->IsA<AMetropiaEnemyCharacterBase>();
		if (bAvatarIsEnemy == bTargetIsEnemy)
		{
			continue;
		}

		if (!HitActor->Implements<UMetropiaCombatInterface>() || IMetropiaCombatInterface::Execute_IsDead(HitActor))
		{
			continue;
		}

		// 저스트 회피로 이 공격자를 흘린 대상은 타격이 없던 것으로 친다. ( KAN-724 )
		if (const UMetropiaJustDodgeComponent* JustDodge = HitActor->FindComponentByClass<UMetropiaJustDodgeComponent>())
		{
			if (JustDodge->IsDodgingAttacker(Avatar))
			{
				continue;
			}
		}

		if (!UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor))
		{
			continue;
		}

		DamagedActors.Add(HitActor);
		CallDamage(HitActor);
		OnSkillHitActor(HitActor);
	}
}

void UMetropiaEnemySkillAttack::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	UnbindMontageDelegates();

	if (bInterrupted)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UMetropiaEnemySkillAttack::OnMontageNotifyBeginReceived(
	FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		return;
	}

	// 몽타주에 심어둔 HitCheck 노티파이 시점에만 실제 피해 판정을 실행한다.
	// 애니메이션 타격 프레임과 게임 판정 프레임을 맞추기 위한 처리다.
	if (NotifyName == HitCheckNotifyName)
	{
		PerformHitCheck();
		return;
	}

	// 앞쪽 폭발처럼 위치/크기가 다른 타격은 Notify 이름으로 찾아 각자의 구로 판정한다.
	for (const FMetropiaSkillHitCheck& HitCheck : AdditionalHitChecks)
	{
		if (HitCheck.NotifyName == NotifyName)
		{
			PerformHitCheckAt(HitCheck.ForwardOffset, HitCheck.Radius);
			return;
		}
	}
}

void UMetropiaEnemySkillAttack::OnMontageNotifyEndReceived(
	FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
}

void UMetropiaEnemySkillAttack::BindMontageDelegates(UAnimInstance* AnimInstance)
{
	if (!AnimInstance)
	{
		return;
	}

	AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	AnimInstance->OnPlayMontageNotifyEnd.RemoveDynamic(this, &ThisClass::OnMontageNotifyEndReceived);
	AnimInstance->OnPlayMontageNotifyEnd.AddDynamic(this, &ThisClass::OnMontageNotifyEndReceived);
}

void UMetropiaEnemySkillAttack::UnbindMontageDelegates()
{
	if (UAnimInstance* AnimInstance = CurrentAnimInstance.Get())
	{
		AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
		AnimInstance->OnPlayMontageNotifyEnd.RemoveDynamic(this, &ThisClass::OnMontageNotifyEndReceived);
	}

	CurrentAnimInstance.Reset();
	CurrentMontage.Reset();
	CurrentMontageInstanceID = INDEX_NONE;
}

bool UMetropiaEnemySkillAttack::IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const
{
	return CurrentMontage.IsValid() &&
		CurrentMontageInstanceID != INDEX_NONE &&
		BranchingPointNotifyPayload.MontageInstanceID == CurrentMontageInstanceID;
}

void UMetropiaEnemySkillAttack::OnSkillHitActor(AActor* TargetActor)
{
}
