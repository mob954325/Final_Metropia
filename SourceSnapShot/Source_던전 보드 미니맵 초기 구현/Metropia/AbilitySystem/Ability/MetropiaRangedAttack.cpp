/**
 * @class : Ability에서 원거리 전투의 데미지를 관리하는 UMetropiaRangedAttack 클래스
 * @authors : 이창진
 */

#include "MetropiaRangedAttack.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Metropia/AbilitySystem/AbilityTask/MetropiaTargetDataUnderMouse.h"
#include "Metropia/Actor/Weapons/MetropiaProjectile.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Interaction/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

namespace MetropiaRangedAttackNotify
{
	static const FName FireNotifyName(TEXT("AN_MontageEvent"));
}

UMetropiaRangedAttack::UMetropiaRangedAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	ActivationBlockedTags.AddTag(FMetropiaGameplayTags::Get().State_Rolling);
}

void UMetropiaRangedAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                         const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                         const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UMetropiaTargetDataUnderMouse* TargetDataTask = UMetropiaTargetDataUnderMouse::CreateTargetDataUnderMouse(this);
	if (!TargetDataTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	TargetDataTask->ValidData.AddDynamic(this, &ThisClass::OnTargetDataReady);
	TargetDataTask->ReadyForActivation();
}

void UMetropiaRangedAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	UnbindMontageDelegates();
	bProjectileSpawnedForCurrentActivation = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

/**
 *	@brief : 시전자의 특정 소켓 위치에서, 목표 지점을 향해, 데미지 정보가 세팅된 투사체를 서버에서 생성합니다.
 *	@details :
 *					1. 누가 쏘는지 확인
 *					2. 어디서 발사할지 결정
 *					3. 어느 방향으로 날아갈지 계산
 *					4. 프로젝트 액터를 생성
 *					5. 데미지 관련 설정 주입
 *					6. 생성 완료
 *
 *				GAS 기준:
 *					OwnerActor: 논리적인 소유자
 *					AvatarActor: 실제 세계에서 행동하는 액터
 */
void UMetropiaRangedAttack::SpawnProjectile(const FVector& ProjectileTargetLocation, const FGameplayTag& SocketTag,
	bool bOverridePitch, float PitchOverride)
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor || !ProjectileClass)
	{
		return;
	}

	// 투사체에 대한 권한이 서버에게 있다는 것을 보장하기
	const bool bIsServer = AvatarActor->HasAuthority();
	if (!bIsServer) return;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector SocketLocation = IMetropiaCombatInterface::Execute_GetCombatSocketLocation(
		AvatarActor,
		SocketTag);

	const FVector TargetLocation = ProjectileTargetLocation.IsNearlyZero()
		? SocketLocation + AvatarActor->GetActorForwardVector() * 5000.f
		: ProjectileTargetLocation;

	FRotator Rotation = (TargetLocation - SocketLocation).Rotation();
	if (bOverridePitch) Rotation.Pitch = PitchOverride;

	FTransform SpawnTransform;
	SpawnTransform.SetLocation(SocketLocation);
	SpawnTransform.SetRotation(Rotation.Quaternion());

	// BeginPlay 전에 필요한 데이터를 세팅하기 위해 지연 생성
	AMetropiaProjectile* projectile = World->SpawnActorDeferred<AMetropiaProjectile>(
		ProjectileClass,
		SpawnTransform,
		GetOwningActorFromActorInfo(),
		Cast<APawn>(GetOwningActorFromActorInfo()),
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
		);

	if (!projectile)
	{
		return;
	}

	projectile->DamageEffectParams = MakeDamageEffectParamsFromClassDefaults(nullptr, bOverridePitch, PitchOverride);
	projectile->FinishSpawning(SpawnTransform);
}

void UMetropiaRangedAttack::SpawnProjectileAtCachedTarget(bool bOverridePitch, float PitchOverride)
{
	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag SocketTag = ProjectileSocketTag.IsValid() ? ProjectileSocketTag : GameplayTags.CombatSocket_LeftHand;
	SpawnProjectile(CachedTargetLocation, SocketTag, bOverridePitch, PitchOverride);
}

void UMetropiaRangedAttack::OnTargetDataReady(const FGameplayAbilityTargetDataHandle& DataHandle)
{
	FVector TargetLocation;
	if (!TryExtractTargetLocation(DataHandle, TargetLocation))
	{
		if (const AActor* AvatarActor = GetAvatarActorFromActorInfo())
		{
			TargetLocation = AvatarActor->GetActorLocation() + AvatarActor->GetActorForwardVector() * 5000.f;
		}
	}

	CachedTargetLocation = TargetLocation;

	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo());
	if (!MetropiaCharacter || !MetropiaCharacter->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	MetropiaCharacter->FaceTargetLocation(CachedTargetLocation);

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag MontageTag = AttackMontageTag.IsValid() ? AttackMontageTag : GameplayTags.Montage_Attack_4;
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(MetropiaCharacter, MontageTag);
	if (!MontageTagContainer.Montage)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("UMetropiaRangedAttack: Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, MontageTagContainer.Montage);
	if (!MontageTask)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	MontageTask->ReadyForActivation();

	UAnimInstance* AnimInstance = MetropiaCharacter->GetMesh() ? MetropiaCharacter->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	UnbindMontageDelegates();
	CurrentAnimInstance = AnimInstance;
	CurrentMontage = MontageTagContainer.Montage;
	bProjectileSpawnedForCurrentActivation = false;

	if (FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(MontageTagContainer.Montage))
	{
		CurrentMontageInstanceID = MontageInstance->GetInstanceID();
	}
	else
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	BindMontageDelegates(AnimInstance);
}

void UMetropiaRangedAttack::OnRangedMontageFinished()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UMetropiaRangedAttack::HandleProjectileSpawnNotify()
{
	if (bProjectileSpawnedForCurrentActivation)
	{
		return;
	}

	bProjectileSpawnedForCurrentActivation = true;
	SpawnProjectileAtCachedTarget();
}

bool UMetropiaRangedAttack::TryExtractTargetLocation(const FGameplayAbilityTargetDataHandle& DataHandle, FVector& OutTargetLocation) const
{
	if (DataHandle.Num() == 0)
	{
		return false;
	}

	const FGameplayAbilityTargetData* TargetData = DataHandle.Get(0);
	if (!TargetData)
	{
		return false;
	}

	const FHitResult* HitResult = TargetData->GetHitResult();
	if (!HitResult)
	{
		return false;
	}

	OutTargetLocation = HitResult->bBlockingHit ? HitResult->ImpactPoint : HitResult->TraceEnd;
	return true;
}

void UMetropiaRangedAttack::OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		return;
	}

	if (NotifyName == MetropiaRangedAttackNotify::FireNotifyName)
	{
		HandleProjectileSpawnNotify();
	}
}

bool UMetropiaRangedAttack::IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const
{
	return CurrentMontage.IsValid() &&
		CurrentMontageInstanceID != INDEX_NONE &&
		BranchingPointNotifyPayload.MontageInstanceID == CurrentMontageInstanceID;
}

void UMetropiaRangedAttack::BindMontageDelegates(UAnimInstance* AnimInstance)
{
	if (!AnimInstance)
	{
		return;
	}

	AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
}

void UMetropiaRangedAttack::UnbindMontageDelegates()
{
	if (UAnimInstance* AnimInstance = CurrentAnimInstance.Get())
	{
		AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	}

	CurrentAnimInstance.Reset();
	CurrentMontage.Reset();
	CurrentMontageInstanceID = INDEX_NONE;
}
