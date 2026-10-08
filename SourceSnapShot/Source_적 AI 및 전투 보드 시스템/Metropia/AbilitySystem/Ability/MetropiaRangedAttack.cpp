/**
 * @class : Ability에서 원거리 전투의 데미지를 관리하는 UMetropiaRangedAttack 클래스
 * @authors : 이창진, 강성근
 * @brief : 
 * [260707] 공탄 격발 사운드 Loop 버그 수정: 공탄 분기에서 즉시 EndAbility 호출을 제거하고 입력 해제(OnDryFireInputReleased) 시점에만 종료하도록 변경
 * [260707] 바닥 타겟팅 해결: 커서 광선을 지형/허공 헤드라인 평면으로 재투영하는 하이브리드 조준점(CalculateHybridAimPosition)으로 교체. 투사체 방향과 캐릭터 회전이 동일 조준점을 공유
 * [260714] 사격 시점 치명타 존 저장(고정 반지름)과 디버그 구 표시 추가
 * @date 2026-07-07
 */

#include "MetropiaRangedAttack.h"
#include "DrawDebugHelpers.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Metropia/AbilitySystem/AbilityTask/MetropiaTargetDataUnderMouse.h"
#include "Metropia/Actor/Item/MetropiaProjectile.h"
#include "Metropia/Actor/Item/MetropiaProjectileSettings.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

namespace MetropiaRangedAttackNotify
{
	static const FName FireNotifyName(TEXT("AN_MontageEvent"));
	static const FName DryFireSoundId(TEXT("SFX_Pistol_DryFire"));

	static FString BoolString(const bool bValue)
	{
		return bValue ? TEXT("true") : TEXT("false");
	}

	static FString TagString(const FGameplayTag& Tag)
	{
		return Tag.IsValid() ? Tag.ToString() : TEXT("<invalid>");
	}
}

UMetropiaRangedAttack::UMetropiaRangedAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	InputActivationPriority = 100;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_Reloading);
}

bool UMetropiaRangedAttack::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	const bool bSuperCanActivate = Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
	const bool bHasEquippedRangedWeapon = HasEquippedRangedWeapon(ActorInfo);
	const bool bCanActivate = bSuperCanActivate && bHasEquippedRangedWeapon;
	UE_LOG(
		LogGameplayTags,
		Warning,
		TEXT("[MetropiaGAS][Ranged][CanActivate] ability=%s class=%s super=%s hasRangedWeapon=%s result=%s startupInput=%s priority=%d blockedTags=%s avatar=%s owner=%s"),
		*GetNameSafe(this),
		*GetNameSafe(GetClass()),
		*MetropiaRangedAttackNotify::BoolString(bSuperCanActivate),
		*MetropiaRangedAttackNotify::BoolString(bHasEquippedRangedWeapon),
		*MetropiaRangedAttackNotify::BoolString(bCanActivate),
		*MetropiaRangedAttackNotify::TagString(StartupInputTag),
		InputActivationPriority,
		*ActivationBlockedTags.ToStringSimple(),
		*GetNameSafe(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr),
		*GetNameSafe(ActorInfo ? ActorInfo->OwnerActor.Get() : nullptr));
	return bCanActivate;
}

void UMetropiaRangedAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                         const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                         const FGameplayEventData* TriggerEventData)
{
	const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const bool bHasEquippedRangedWeapon = HasEquippedRangedWeapon();
	const bool bHasAmmoForShot = HasAmmoForShot();
	UE_LOG(
		LogGameplayTags,
		Warning,
		TEXT("[MetropiaGAS][Ranged][Activate] begin ability=%s class=%s avatar=%s authoritative=%s hasRangedWeapon=%s hasAmmo=%s projectileClass=%s montageTag=%s socketTag=%s"),
		*GetNameSafe(this),
		*GetNameSafe(GetClass()),
		*GetNameSafe(AvatarActor),
		*MetropiaRangedAttackNotify::BoolString(IsValid(AvatarActor) && AvatarActor->HasAuthority()),
		*MetropiaRangedAttackNotify::BoolString(bHasEquippedRangedWeapon),
		*MetropiaRangedAttackNotify::BoolString(bHasAmmoForShot),
		*GetNameSafe(ProjectileClass),
		*MetropiaRangedAttackNotify::TagString(AttackMontageTag),
		*MetropiaRangedAttackNotify::TagString(ProjectileSocketTag));

	if (ShouldPlayDryFireSFXForState(bHasEquippedRangedWeapon, bHasAmmoForShot))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] dry fire path: play SFX and wait input release"));
		PlayDryFireSFX();

		UAbilityTask_WaitInputRelease* WaitInputReleaseTask = UAbilityTask_WaitInputRelease::WaitInputRelease(this, true);
		if (!WaitInputReleaseTask)
		{
			UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][Activate] WaitInputReleaseTask is null"));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}

		WaitInputReleaseTask->OnRelease.AddDynamic(this, &ThisClass::OnDryFireInputReleased);
		WaitInputReleaseTask->ReadyForActivation();
		// 입력을 뗄 때까지 어빌리티를 유지해 공탄음이 1회만 재생되도록 한다. 종료는 OnDryFireInputReleased가 담당.
		return;
	}

	if (IsValid(AvatarActor) && AvatarActor->HasAuthority() && !bHasAmmoForShot)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] server has no ammo, ending ability"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] CommitAbility failed"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] CommitAbility succeeded"));

	UMetropiaTargetDataUnderMouse* TargetDataTask = UMetropiaTargetDataUnderMouse::CreateTargetDataUnderMouse(this);
	if (!TargetDataTask)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][Activate] TargetDataTask is null"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] TargetDataTask ready"));
	TargetDataTask->ValidData.AddDynamic(this, &ThisClass::OnTargetDataReady);
	TargetDataTask->ReadyForActivation();
}

void UMetropiaRangedAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	UE_LOG(
		LogGameplayTags,
		Warning,
		TEXT("[MetropiaGAS][Ranged][EndAbility] ability=%s class=%s replicate=%s cancelled=%s projectileSpawned=%s"),
		*GetNameSafe(this),
		*GetNameSafe(GetClass()),
		*MetropiaRangedAttackNotify::BoolString(bReplicateEndAbility),
		*MetropiaRangedAttackNotify::BoolString(bWasCancelled),
		*MetropiaRangedAttackNotify::BoolString(bProjectileSpawnedForCurrentActivation));
	UnbindMontageDelegates();
	bProjectileSpawnedForCurrentActivation = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// 발사 이후에 장착 무기의 탄창 탄약을 줄인다.
void UMetropiaRangedAttack::DecreaseAmmoCount()
{
	// 현재 액터 있는지 판단하고
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!IsValid(AvatarActor) || !AvatarActor->HasAuthority())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DecreaseAmmo] skipped authority avatar=%s"), *GetNameSafe(AvatarActor));
		return;
	}

	UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent))
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][DecreaseAmmo] inventory is null"));
		return;
	}

	const bool bConsumed = InventoryComponent->ConsumeLoadedAmmoInEquippedWeapon();
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DecreaseAmmo] consumed=%s inventory=%s"), *MetropiaRangedAttackNotify::BoolString(bConsumed), *GetNameSafe(InventoryComponent));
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
	UE_LOG(
		LogGameplayTags,
		Warning,
		TEXT("[MetropiaGAS][Ranged][SpawnProjectile] begin target=%s socketTag=%s overridePitch=%s pitch=%f projectileClass=%s"),
		*ProjectileTargetLocation.ToString(),
		*MetropiaRangedAttackNotify::TagString(SocketTag),
		*MetropiaRangedAttackNotify::BoolString(bOverridePitch),
		PitchOverride,
		*GetNameSafe(ProjectileClass));

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor || !ProjectileClass)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] missing avatar or projectile class avatar=%s projectileClass=%s"), *GetNameSafe(AvatarActor), *GetNameSafe(ProjectileClass));
		return;
	}

	// 투사체에 대한 권한이 서버에게 있다는 것을 보장하기
	const bool bIsServer = AvatarActor->HasAuthority();
	if (!bIsServer)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] skipped because avatar has no authority avatar=%s"), *GetNameSafe(AvatarActor));
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] world is null"));
		return;
	}

	const FVector SocketLocation = IMetropiaCombatInterface::Execute_GetCombatSocketLocation(
		AvatarActor,
		SocketTag);
	
	// 2026-07-07 Update
	// Z값 높이만 맞춰보기 (실패)
	const FVector TargetLocation = ProjectileTargetLocation.IsNearlyZero()
		? SocketLocation + AvatarActor->GetActorForwardVector() * 5000.f
		: ProjectileTargetLocation; //FVector(ProjectileTargetLocation.X, ProjectileTargetLocation.Y, SocketLocation.Z);

	FRotator Rotation = (TargetLocation - SocketLocation).Rotation();
	if (bOverridePitch) Rotation.Pitch = PitchOverride;

	// 파생 클래스가 발사 직전 회전을 보정할 수 있는 훅. 기본은 무보정. (SpreadRangedAttack이 탄 분산을 적용)
	Rotation = AdjustProjectileSpawnRotation(Rotation);

	UE_LOG(
		LogGameplayTags,
		Warning,
		TEXT("[MetropiaGAS][Ranged][SpawnProjectile] socketLocation=%s targetLocation=%s rotation=%s owner=%s instigator=%s"),
		*SocketLocation.ToString(),
		*TargetLocation.ToString(),
		*Rotation.ToString(),
		*GetNameSafe(GetOwningActorFromActorInfo()),
		*GetNameSafe(Cast<APawn>(GetOwningActorFromActorInfo())));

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
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] SpawnActorDeferred failed"));
		return;
	}

	projectile->DamageEffectParams = MakeDamageEffectParamsFromClassDefaults(nullptr, bOverridePitch, PitchOverride);

	// 사격 시점의 치명타 존(크로스헤어 사격범위)을 투사체에 저장한다. 중심은 조준점, 반지름은 고정값(EditAnywhere).
	projectile->CritZoneCenter = TargetLocation;
	projectile->CritZoneRadius = CritZoneRadius;

#if ENABLE_DRAW_DEBUG
	// 디버깅용: 사격 때마다 판정 구를 표시한다. (Shipping 빌드에서는 컴파일 제외)
	if (bDebugDrawCritZone)
	{
		DrawDebugSphere(World, TargetLocation, CritZoneRadius, 16, FColor::Yellow, false, CritZoneDebugDrawDuration);
	}
#endif

	// 프로젝트 세팅(Game > Metropia Projectile Settings)의 전역 배율로 플레이어 무기 탄속을 조절한다.
	// FinishSpawning에서 Velocity가 InitialSpeed 기준으로 계산되므로 그 전에 적용해야 한다.
	if (projectile->ProjectileMovementComponent)
	{
		const float SpeedMultiplier = GetDefault<UMetropiaProjectileSettings>()->PlayerProjectileSpeedMultiplier;
		projectile->ProjectileMovementComponent->InitialSpeed *= SpeedMultiplier;
		projectile->ProjectileMovementComponent->MaxSpeed *= SpeedMultiplier;
	}

	projectile->FinishSpawning(SpawnTransform);
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] spawned projectile=%s"), *GetNameSafe(projectile));
	DecreaseAmmoCount();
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
	const bool bExtractedTarget = TryExtractTargetLocation(DataHandle, TargetLocation);
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] dataCount=%d extracted=%s targetBeforeFallback=%s"), DataHandle.Num(), *MetropiaRangedAttackNotify::BoolString(bExtractedTarget), *TargetLocation.ToString());
	if (!bExtractedTarget)
	{
		if (const AActor* AvatarActor = GetAvatarActorFromActorInfo())
		{
			TargetLocation = AvatarActor->GetActorLocation() + AvatarActor->GetActorForwardVector() * 5000.f;
		}
	}

	CachedTargetLocation = TargetLocation;
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] cachedTarget=%s"), *CachedTargetLocation.ToString());

	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo());
	if (!MetropiaCharacter || !MetropiaCharacter->Implements<UMetropiaCombatInterface>())
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][TargetData] avatar is not valid MetropiaCombatInterface avatar=%s"), *GetNameSafe(GetAvatarActorFromActorInfo()));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	MetropiaCharacter->FaceTargetLocation(CachedTargetLocation);

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag MontageTag = AttackMontageTag.IsValid() ? AttackMontageTag : GameplayTags.Montage_Attack_4;
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(MetropiaCharacter, MontageTag);
	if (!MontageTagContainer.Montage)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] montage found tag=%s montage=%s socketTag=%s"), *MontageTag.ToString(), *GetNameSafe(MontageTagContainer.Montage), *MetropiaRangedAttackNotify::TagString(MontageTagContainer.SocketTag));

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, MontageTagContainer.Montage);
	if (!MontageTask)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][TargetData] MontageTask is null"));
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
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][TargetData] AnimInstance is null mesh=%s"), *GetNameSafe(MetropiaCharacter->GetMesh()));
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
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] active montage instance id=%d"), CurrentMontageInstanceID);
	}
	else
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][TargetData] active montage instance not found montage=%s"), *GetNameSafe(MontageTagContainer.Montage));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	BindMontageDelegates(AnimInstance);
}

void UMetropiaRangedAttack::OnRangedMontageFinished()
{
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][MontageFinished] active=%s ability=%s"), *MetropiaRangedAttackNotify::BoolString(IsActive()), *GetNameSafe(this));
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UMetropiaRangedAttack::OnDryFireInputReleased(float TimeHeld)
{
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DryFireReleased] timeHeld=%f active=%s"), TimeHeld, *MetropiaRangedAttackNotify::BoolString(IsActive()));
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UMetropiaRangedAttack::HandleProjectileSpawnNotify()
{
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][FireNotify] begin spawnedAlready=%s fireOnce=%s"), *MetropiaRangedAttackNotify::BoolString(bProjectileSpawnedForCurrentActivation), *MetropiaRangedAttackNotify::BoolString(ShouldFireOnlyOncePerActivation()));
	if (ShouldFireOnlyOncePerActivation() && bProjectileSpawnedForCurrentActivation)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][FireNotify] skipped duplicate fire notify"));
		return;
	}

	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (IsValid(AvatarActor) && AvatarActor->HasAuthority() && !HasAmmoForShot())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][FireNotify] server has no ammo at notify time"));
		if (ShouldPlayDryFireSFX())
		{
			PlayDryFireSFX();
		}

		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	bProjectileSpawnedForCurrentActivation = true;
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][FireNotify] spawning projectile at cached target=%s"), *CachedTargetLocation.ToString());
	
	SpawnProjectileAtCachedTarget();
}

FRotator UMetropiaRangedAttack::AdjustProjectileSpawnRotation(const FRotator& InRotation)
{
	return InRotation;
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

	// 260707 업데이트
	// 쿼터뷰 Perspective에서 커서가 바닥을 맞으면 조준점이 발밑으로 잡히므로,
	// 지형 높낮이/허공을 모두 반영한 헤드라인 평면으로 재투영한다.
	// 레이저/캐릭터 회전과 동일 조준점을 쓰도록 공용 계산(MetropiaMathLibrary)을 호출한다.
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const float CharacterZ = AvatarActor ? AvatarActor->GetActorLocation().Z : HitResult->ImpactPoint.Z;
	OutTargetLocation = UMetropiaMathLibrary::CalculateHybridAimPosition(*HitResult, CharacterZ, AimHeightOffset);
	return true;
}

void UMetropiaRangedAttack::OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	UE_LOG(
		LogGameplayTags,
		Warning,
		TEXT("[MetropiaGAS][Ranged][NotifyBegin] notify=%s payloadInstance=%d expectedInstance=%d currentMontage=%s"),
		*NotifyName.ToString(),
		BranchingPointNotifyPayload.MontageInstanceID,
		CurrentMontageInstanceID,
		*GetNameSafe(CurrentMontage.Get()));

	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][NotifyBegin] ignored invalid notify instance"));
		return;
	}

	if (NotifyName == MetropiaRangedAttackNotify::FireNotifyName)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][NotifyBegin] fire notify matched"));
		HandleProjectileSpawnNotify();
	}
}

bool UMetropiaRangedAttack::IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const
{
	return CurrentMontage.IsValid() &&
		CurrentMontageInstanceID != INDEX_NONE &&
		BranchingPointNotifyPayload.MontageInstanceID == CurrentMontageInstanceID;
}

bool UMetropiaRangedAttack::HasAmmoForShot() const
{
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	const bool bHasAmmo = IsValid(InventoryComponent) && InventoryComponent->HasLoadedAmmoInEquippedWeapon();
	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][HasAmmo] inventory=%s result=%s"), *GetNameSafe(InventoryComponent), *MetropiaRangedAttackNotify::BoolString(bHasAmmo));
	return bHasAmmo;
}

bool UMetropiaRangedAttack::HasEquippedRangedWeapon() const
{
	return HasEquippedRangedWeapon(GetCurrentActorInfo());
}

bool UMetropiaRangedAttack::HasEquippedRangedWeapon(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponentFromActorInfo(ActorInfo);
	const UInv_InventoryItem* EquippedRangedWeapon = IsValid(InventoryComponent) ? InventoryComponent->GetEquippedRangedWeapon() : nullptr;
	const int32 EquippedCount = IsValid(InventoryComponent) ? InventoryComponent->GetEquippedItems().Num() : 0;
	const bool bHasEquippedRangedWeapon = IsValid(InventoryComponent) && IsValid(EquippedRangedWeapon);
	UE_LOG(
		LogGameplayTags,
		Warning,
		TEXT("[MetropiaGAS][Ranged][HasEquippedRangedWeapon] inventory=%s equippedCount=%d equippedRangedWeapon=%s result=%s"),
		*GetNameSafe(InventoryComponent),
		EquippedCount,
		*GetNameSafe(EquippedRangedWeapon),
		*MetropiaRangedAttackNotify::BoolString(bHasEquippedRangedWeapon));
	return bHasEquippedRangedWeapon;
}

bool UMetropiaRangedAttack::ShouldPlayDryFireSFXForState(bool bHasEquippedRangedWeapon, bool bHasAmmoForShot)
{
	return bHasEquippedRangedWeapon && !bHasAmmoForShot;
}

bool UMetropiaRangedAttack::ShouldPlayDryFireSFX() const
{
	return ShouldPlayDryFireSFXForState(HasEquippedRangedWeapon(), HasAmmoForShot());
}

void UMetropiaRangedAttack::PlayDryFireSFX() const
{
	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	const APlayerController* PlayerController = ActorInfo ? ActorInfo->PlayerController.Get() : nullptr;
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DryFireSFX] skipped playerController=%s local=%s"), *GetNameSafe(PlayerController), *MetropiaRangedAttackNotify::BoolString(IsValid(PlayerController) && PlayerController->IsLocalController()));
		return;
	}

	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!IsValid(AvatarActor))
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][DryFireSFX] avatar is null"));
		return;
	}

	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DryFireSFX] play sound avatar=%s sound=%s"), *GetNameSafe(AvatarActor), *MetropiaRangedAttackNotify::DryFireSoundId.ToString());
	
	// 
	
	UMetropiaSoundFunctionLibrary::PlaySFX(
		AvatarActor,
		MetropiaRangedAttackNotify::DryFireSoundId,
		FVector::ZeroVector);
}

bool UMetropiaRangedAttack::ShouldFireOnlyOncePerActivation() const
{
	return true;
}

bool UMetropiaRangedAttack::GetEquippedWeaponAmmo(FGameplayTag& OutAmmoItemType, int32& OutAmmoCostPerShot) const
{
	OutAmmoItemType = FGameplayTag::EmptyTag;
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

	return false;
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
