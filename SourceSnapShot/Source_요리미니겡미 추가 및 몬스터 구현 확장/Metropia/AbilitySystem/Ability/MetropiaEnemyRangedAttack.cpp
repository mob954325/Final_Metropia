#include "MetropiaEnemyRangedAttack.h"

#include "AIController.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AITypes.h"
#include "GameFramework/Character.h"
#include "Metropia/Actor/Item/MetropiaProjectile.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Enemy/MetropiaRivalPlayerEnemy.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaEnemyRangedAttack::UMetropiaEnemyRangedAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UMetropiaEnemyRangedAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                  const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                  const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	if (!IsValid(AvatarActor) || !AvatarActor->HasAuthority() || !AvatarActor->Implements<UMetropiaCombatInterface>())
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

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CachedTargetLocation = AvatarActor->GetActorLocation() + AvatarActor->GetActorForwardVector() * 5000.f;
	if (const AAIController* AIController = Cast<AAIController>(AvatarCharacter->GetController()))
	{
		if (const AActor* FocusActor = AIController->GetFocusActor())
		{
			CachedTargetLocation = FocusActor->GetActorLocation();
		}
		else
		{
			const FVector FocalPoint = AIController->GetFocalPoint();
			if (FAISystem::IsValidLocation(FocalPoint) && !FocalPoint.IsNearlyZero())
			{
				CachedTargetLocation = FocalPoint;
			}
		}
	}

	FVector TargetDirection = CachedTargetLocation - AvatarActor->GetActorLocation();
	TargetDirection.Z = 0.f;
	if (!TargetDirection.IsNearlyZero())
	{
		AvatarActor->SetActorRotation(TargetDirection.Rotation());
	}

	FGameplayTag MontageTag = AttackMontageTag;
	if (!MontageTag.IsValid())
	{
		MontageTag = StartupInputTag;
	}
	if (!MontageTag.IsValid())
	{
		MontageTag = FMetropiaGameplayTags::Get().Montage_Attack_4;
	}
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(AvatarActor, MontageTag);
	if (!MontageTagContainer.Montage)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaEnemyRangedAttack::ActivateAbility Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAnimInstance* AnimInstance = AvatarCharacter->GetMesh() ? AvatarCharacter->GetMesh()->GetAnimInstance() : nullptr;
	if (!IsValid(AnimInstance))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UnbindMontageDelegates();
	CurrentAnimInstance = AnimInstance;
	CurrentMontage = MontageTagContainer.Montage;
	CurrentMontageInstanceID = INDEX_NONE;
	bProjectileSpawnedForCurrentActivation = false;

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		MontageTagContainer.Montage);
	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	MontageTask->ReadyForActivation();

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
}

void UMetropiaEnemyRangedAttack::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	UnbindMontageDelegates();
	bProjectileSpawnedForCurrentActivation = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaEnemyRangedAttack::DecreaseAmmoCount()
{
	// 총알 소모
}

void UMetropiaEnemyRangedAttack::SpawnProjectile(const FVector& ProjectileTargetLocation, const FGameplayTag& SocketTag,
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
	const FVector SpawnLocation = SocketLocation.IsNearlyZero()
		? AvatarActor->GetActorLocation() + FVector(0.f, 0.f, 88.f)
		: SocketLocation;

	const FVector TargetLocation = ProjectileTargetLocation.IsNearlyZero()
		? SpawnLocation + AvatarActor->GetActorForwardVector() * 5000.f
		: ProjectileTargetLocation;

	FRotator Rotation = (TargetLocation - SpawnLocation).Rotation();
	if (bOverridePitch) Rotation.Pitch = PitchOverride;

	FTransform SpawnTransform;
	SpawnTransform.SetLocation(SpawnLocation);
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
	DecreaseAmmoCount();
}

void UMetropiaEnemyRangedAttack::SpawnProjectileAtCachedTarget(bool bOverridePitch, float PitchOverride)
{
	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag SocketTag = ProjectileSocketTag.IsValid() ? ProjectileSocketTag : GameplayTags.CombatSocket_LeftHand;
	SpawnProjectile(CachedTargetLocation, SocketTag, bOverridePitch, PitchOverride);
}

void UMetropiaEnemyRangedAttack::OnTargetDataReady(const FGameplayAbilityTargetDataHandle& DataHandle)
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

	// 1. BlackBoard에 Target을 바라보게 만들기 , FaceToTargetLocation...
	AMetropiaRivalPlayerEnemy* enemyCharacter = Cast<AMetropiaRivalPlayerEnemy>(GetAvatarActorFromActorInfo());
	
	
	FGameplayTag MontageTag = AttackMontageTag;
	if (!MontageTag.IsValid())
	{
		MontageTag = StartupInputTag;
	}
	if (!MontageTag.IsValid())
	{
		MontageTag = FMetropiaGameplayTags::Get().Montage_Attack_4;
	}
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(enemyCharacter, MontageTag);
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

	UAnimInstance* AnimInstance = enemyCharacter->GetMesh() ? enemyCharacter->GetMesh()->GetAnimInstance() : nullptr;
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

void UMetropiaEnemyRangedAttack::OnRangedMontageFinished()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UMetropiaEnemyRangedAttack::HandleProjectileSpawnNotify()
{
	if (bProjectileSpawnedForCurrentActivation)
	{
		return;
	}

	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (IsValid(AvatarActor) && AvatarActor->HasAuthority() && !HasAmmoForShot())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	bProjectileSpawnedForCurrentActivation = true;
	SpawnProjectileAtCachedTarget();
}

bool UMetropiaEnemyRangedAttack::TryExtractTargetLocation(const FGameplayAbilityTargetDataHandle& DataHandle,
	FVector& OutTargetLocation) const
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


void UMetropiaEnemyRangedAttack::OnMontageNotifyBeginReceived(FName NotifyName,
	const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		return;
	}

	if (NotifyName == FireNotifyName)
	{
		HandleProjectileSpawnNotify();
	}
}

bool UMetropiaEnemyRangedAttack::IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const
{
	return CurrentMontage.IsValid() &&
		CurrentMontageInstanceID != INDEX_NONE &&
		BranchingPointNotifyPayload.MontageInstanceID == CurrentMontageInstanceID;
}

bool UMetropiaEnemyRangedAttack::GetEquippedWeaponAmmo(FGameplayTag& OutAmmoItemType, int32& OutAmmoCostPerShot) const
{
	// todo 적의 인벤토리를 받아서 무기의 탄약을 찾고 소모시키는 코드 추가
	
	/*OutAmmoItemType = FGameplayTag::EmptyTag;
	OutAmmoCostPerShot = 0;

	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent))
	{
		return false;
	}

	for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
	{
		if (!IsValid(EquippedItem))
		{
			continue;
		}

		const FInv_WeaponAmmoFragment* AmmoFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponAmmoFragment>();
		if (!AmmoFragment || !AmmoFragment->IsValidRangedWeapon())
		{
			continue;
		}

		OutAmmoItemType = AmmoFragment->GetAmmoItemType();
		OutAmmoCostPerShot = AmmoFragment->GetAmmoCostPerShot();
		return true;
	}

	return false;*/
	
	return true;
}

bool UMetropiaEnemyRangedAttack::HasAmmoForShot() const
{
	// todo : 적의 인벤토리에 탄약이 있는지 확인하는 코드로 변경하기 
	// GameplayTag AmmoItemType;
	// nt32 AmmoCostPerShot = 0;
	// f (!GetEquippedWeaponAmmo(AmmoItemType, AmmoCostPerShot))
	// 
	// 	return false;
	// 
	// onst UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	// eturn IsValid(InventoryComponent) && InventoryComponent->HasItemByType(AmmoItemType, AmmoCostPerShot);
	
	return true;
}

void UMetropiaEnemyRangedAttack::BindMontageDelegates(UAnimInstance* AnimInstance)
{
	if (!AnimInstance)
	{
		return;
	}

	AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
}

void UMetropiaEnemyRangedAttack::UnbindMontageDelegates()
{
	if (UAnimInstance* AnimInstance = CurrentAnimInstance.Get())
	{
		AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	}

	CurrentAnimInstance.Reset();
	CurrentMontage.Reset();
	CurrentMontageInstanceID = INDEX_NONE;
}
