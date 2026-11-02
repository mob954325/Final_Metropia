/*
* [261030] 무기별 사격 경로 조회 및 격발 반동 공통 처리
* @date 2026-10-30
*/
/**
 * @class : Ability에서 원거리 전투의 데미지를 관리하는 UMetropiaRangedAttack 클래스
 * @authors : 이창진, 강성근
 * @brief : 
 * [260707] 공탄 격발 사운드 Loop 버그 수정: 공탄 분기에서 즉시 EndAbility 호출을 제거하고 입력 해제(OnDryFireInputReleased) 시점에만 종료하도록 변경
 * [260707] 바닥 타겟팅 해결: 커서 광선을 지형/허공 헤드라인 평면으로 재투영하는 하이브리드 조준점(CalculateHybridAimPosition)으로 교체. 투사체 방향과 캐릭터 회전이 동일 조준점을 공유
 * [260714] 사격 시점 치명타 존 저장(고정 반지름)과 디버그 구 표시 추가
 * [260715] 치명타 반지름/배율을 무기 CritZone Fragment에서 조회(GetEffectiveCritZone)해 투사체에 주입
 * [261020] 어빌리티 실행 중간 중단되도 OnInterrupted를 보낼 수 있게 수정 
 * [261029] 치명타 판정을 우클릭 조준 중에 쏜 탄에만 적용(비조준 시 치명타 존 반지름 0 주입)
 * @date 2026-10-29
 */

#include "MetropiaRangedAttack.h"
#include "DrawDebugHelpers.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/Ability/MetropiaReloadAbility.h"
#include "Metropia/AbilitySystem/AbilityTask/MetropiaTargetDataUnderMouse.h"
#include "Metropia/Actor/Item/MetropiaProjectile.h"
#include "Metropia/Actor/Item/MetropiaProjectilePoolSubsystem.h"
#include "Metropia/Actor/Item/MetropiaProjectileSettings.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

// 발사 조준 진단 ( KAN-787 ). 켜기: Metropia.DebugShotAim 1
// 초록 = 탄이 실제로 나간 방향, 파랑 = 쏘는 순간의 마우스 조준점, 노랑 = 발동 시점에 받아 둔 옛 조준점.
static TAutoConsoleVariable<int32> CVarMetropiaDebugShotAim(
	TEXT("Metropia.DebugShotAim"),
	0,
	TEXT("1이면 발사마다 탄 방향(초록)/현재 조준점(파랑)/옛 조준점(노랑)을 0.5초 그린다."),
	ECVF_Cheat);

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
	// Fragment가 없는 기본 사격은 기존처럼 반동 없이 동작한다.
	DefaultRecoil.SetBaseSpreadAngle(0.0f);
	DefaultRecoil.SetSpreadAnglePerShot(0.0f);
	DefaultRecoil.SetMaxSpreadAngle(0.0f);
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	InputActivationPriority = 100;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_Reloading);

	// 스킬이 바닥을 고르는 중에는 공격이 나가면 안 된다. 입력 가드가 뚫려도 여기서 막힌다.
	// ( KAN-720 QA: 좌클릭 유지가 InputTagHeld로 총을 발사하던 건 )
	ActivationBlockedTags.AddTag(GameplayTags.State_SkillTargeting);

	// 수류탄 등 스킬 몽타주가 재생되는 동안에는 좌클릭 사격이 켜지지 않는다. ( KAN-903 )
	// 사격 몽타주가 스킬 몽타주를 끊거나 어빌리티가 서로 꼬이는 것을 막는다.
	// LMB를 누르고 있으면 시전이 끝난 다음 프레임부터 다시 발사된다.
	ActivationBlockedTags.AddTag(GameplayTags.State_SkillCasting);
}

bool UMetropiaRangedAttack::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	// 좌클릭을 누르고 있으면 매 프레임 불린다. 장착 무기는 한 번만 찾고, 앞 조건이 거짓이면 뒤는 보지 않는다. ( 261020 )
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponentFromActorInfo(ActorInfo);
	const UInv_InventoryItem* EquippedWeapon = IsValid(InventoryComponent) ? InventoryComponent->GetEquippedRangedWeapon() : nullptr;
	const bool bCanActivate = IsValid(EquippedWeapon) && MatchesRequiredWeaponItemId(EquippedWeapon);
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Ranged][CanActivate] ability=%s class=%s super=%s hasRangedWeapon=%s requiredItem=%s matchesWeapon=%s result=%s startupInput=%s priority=%d blockedTags=%s avatar=%s owner=%s"),
		// *GetNameSafe(this),
		// *GetNameSafe(GetClass()),
		// *MetropiaRangedAttackNotify::BoolString(bSuperCanActivate),
		// *MetropiaRangedAttackNotify::BoolString(bHasEquippedRangedWeapon),
		// *RequiredWeaponItemId.ToString(),
		// *MetropiaRangedAttackNotify::BoolString(bMatchesWeapon),
		// *MetropiaRangedAttackNotify::BoolString(bCanActivate),
		// *MetropiaRangedAttackNotify::TagString(StartupInputTag),
		// InputActivationPriority,
		// *ActivationBlockedTags.ToStringSimple(),
		// *GetNameSafe(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr),
		// *GetNameSafe(ActorInfo ? ActorInfo->OwnerActor.Get() : nullptr));
	return bCanActivate;
}

void UMetropiaRangedAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                         const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                         const FGameplayEventData* TriggerEventData)
{
	const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const bool bHasEquippedRangedWeapon = HasEquippedRangedWeapon();
	const bool bHasAmmoForShot = HasAmmoForShot();
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Ranged][Activate] begin ability=%s class=%s avatar=%s authoritative=%s hasRangedWeapon=%s hasAmmo=%s projectileClass=%s montageTag=%s socketTag=%s"),
		// *GetNameSafe(this),
		// *GetNameSafe(GetClass()),
		// *GetNameSafe(AvatarActor),
		// *MetropiaRangedAttackNotify::BoolString(IsValid(AvatarActor) && AvatarActor->HasAuthority()),
		// *MetropiaRangedAttackNotify::BoolString(bHasEquippedRangedWeapon),
		// *MetropiaRangedAttackNotify::BoolString(bHasAmmoForShot),
		// *GetNameSafe(ProjectileClass),
		// *MetropiaRangedAttackNotify::TagString(AttackMontageTag),
		// *MetropiaRangedAttackNotify::TagString(ProjectileSocketTag));

	// 마지막 탄약 소모 시 전환되지 못한 경우에도 빈 총 사격 입력에서 기본 권총 전환을 재확인한다.
	if (IsValid(AvatarActor) && AvatarActor->HasAuthority() && bHasEquippedRangedWeapon && !bHasAmmoForShot)
	{
		UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
		if (IsValid(InventoryComponent) && InventoryComponent->HandleEquippedWeaponOutOfAmmo())
		{
			UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] empty weapon: switched to base weapon"));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}
	}

	if (ShouldPlayDryFireSFXForState(bHasEquippedRangedWeapon, bHasAmmoForShot))
	{
		// KAN-612 : 탄창을 다 쓴 뒤 사격 입력이 들어오면 공탄음이 아니라 바로 재장전을 건다.
		// 사격으로 이어지지는 않는다. 재장전이 실제로 걸린 경우에만 이 어빌리티를 즉시 끝내고,
		// 채울 탄약이 없어 재장전이 안 걸리면 아래 기존 공탄 처리를 그대로 탄다
		// (입력을 뗄 때까지 유지해 공탄음이 1회만 나게 하는 260707 수정을 깨지 않기 위함).
		if (TryStartAutoReloadOnEmptyMagazine())
		{
			UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] empty magazine: auto reload requested, ending ability"));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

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

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] CommitAbility succeeded"));

	UMetropiaTargetDataUnderMouse* TargetDataTask = UMetropiaTargetDataUnderMouse::CreateTargetDataUnderMouse(this);
	if (!TargetDataTask)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][Activate] TargetDataTask is null"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][Activate] TargetDataTask ready"));
	TargetDataTask->ValidData.AddDynamic(this, &ThisClass::OnTargetDataReady);
	TargetDataTask->ReadyForActivation();
}

void UMetropiaRangedAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Ranged][EndAbility] ability=%s class=%s replicate=%s cancelled=%s projectileSpawned=%s"),
		// *GetNameSafe(this),
		// *GetNameSafe(GetClass()),
		// *MetropiaRangedAttackNotify::BoolString(bReplicateEndAbility),
		// *MetropiaRangedAttackNotify::BoolString(bWasCancelled),
		// *MetropiaRangedAttackNotify::BoolString(bProjectileSpawnedForCurrentActivation));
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
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DecreaseAmmo] skipped authority avatar=%s"), *GetNameSafe(AvatarActor));
		return;
	}

	// 펠릿 수와 무관하게 격발 성공 후 한 번만 누적한다.
	AddRecoil(1.0f);

	// 한 발 쏠 때마다 쏜 캐릭터를 잠깐 느리게 한다(사격 감속, KAN-794). 탄 소모는 모든 총이 발사마다 반드시 거치는 자리다.
	if (AMetropiaCharacter* FiringCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo()))
	{
		FiringCharacter->NotifyWeaponFired();
	}

	UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent))
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][DecreaseAmmo] inventory is null"));
		return;
	}

	const bool bConsumed = InventoryComponent->ConsumeLoadedAmmoInEquippedWeapon();
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DecreaseAmmo] consumed=%s inventory=%s"), *MetropiaRangedAttackNotify::BoolString(bConsumed), *GetNameSafe(InventoryComponent));
}

UMetropiaRangedAttack* UMetropiaRangedAttack::FindOnActor(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return nullptr;
	}

	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Actor));
	if (!IsValid(AbilitySystemComponent))
	{
		return nullptr;
	}

	// 여러 원거리 공격 어빌리티가 동시에 부여될 수 있어(예: 일반사격/특수사격/버스트가 항상 함께 부여됨),
	// 부여 순서에 의존하지 않도록 그중 현재 분산각(GetCurrentSpreadAngle)이 가장 큰 것을 고른다.
	// 분산이 없는 어빌리티는 기본 0을 반환하므로, 실제로 분산을 보여줄 어빌리티가 자연스럽게 선택된다.
	// [261030] 위 최대 분산 선택은 폐기했다. 장착 무기, 활성 상태, 마지막 격발, 입력 우선순위로 선택한다.
	UMetropiaRangedAttack* BestMatch = nullptr;
	bool bBestActive = false;
	double BestShotTime = -1.0;
	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (UMetropiaRangedAttack* RangedAttack = Cast<UMetropiaRangedAttack>(Spec.GetPrimaryInstance()))
		{
			const UInv_InventoryComponent* Inventory = RangedAttack->GetOwnerInventoryComponent();
			const UInv_InventoryItem* Weapon = IsValid(Inventory) ? Inventory->GetEquippedRangedWeapon() : nullptr;
			if (!IsValid(Weapon) || !RangedAttack->MatchesRequiredWeaponItemId(Weapon))
			{
				continue;
			}
			// 현재 사격을 우선하고, 종료 후에도 마지막 격발의 회복을 표시한다.
			const bool bActive = Spec.IsActive();
			const double ShotTime = RangedAttack->LastRecoilWeapon.Get() == Weapon ? RangedAttack->LastRecoilTime : -1.0;
			if (!BestMatch || (bActive && !bBestActive)
				|| (bActive == bBestActive && (ShotTime > BestShotTime
					|| (ShotTime == BestShotTime && RangedAttack->InputActivationPriority > BestMatch->InputActivationPriority))))
			{
				BestMatch = RangedAttack;
				bBestActive = bActive;
				BestShotTime = ShotTime;
			}
		}
	}

	return BestMatch;
}

const UMetropiaRangedAttack* UMetropiaRangedAttack::FindActiveOnActor(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return nullptr;
	}

	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Actor));
	if (!IsValid(AbilitySystemComponent))
	{
		return nullptr;
	}

	// 무기별 사격 어빌리티가 전부 함께 부여돼 있으므로, 부여 여부가 아니라 지금 돌고 있는지로 고른다.
	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (!Spec.IsActive())
		{
			continue;
		}

		if (const UMetropiaRangedAttack* RangedAttack = Cast<UMetropiaRangedAttack>(Spec.GetPrimaryInstance()))
		{
			return RangedAttack;
		}
	}

	return nullptr;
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
AMetropiaProjectile* UMetropiaRangedAttack::SpawnProjectileInternal(const FVector& ProjectileTargetLocation, const FGameplayTag& SocketTag,
	bool bOverridePitch, float PitchOverride)
{
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Ranged][SpawnProjectile] begin target=%s socketTag=%s overridePitch=%s pitch=%f projectileClass=%s"),
		// *ProjectileTargetLocation.ToString(),
		// *MetropiaRangedAttackNotify::TagString(SocketTag),
		// *MetropiaRangedAttackNotify::BoolString(bOverridePitch),
		// PitchOverride,
		// *GetNameSafe(ProjectileClass));

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor || !ProjectileClass)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] missing avatar or projectile class avatar=%s projectileClass=%s"), *GetNameSafe(AvatarActor), *GetNameSafe(ProjectileClass));
		return nullptr;
	}

	// 투사체에 대한 권한이 서버에게 있다는 것을 보장하기
	const bool bIsServer = AvatarActor->HasAuthority();
	if (!bIsServer)
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] skipped because avatar has no authority avatar=%s"), *GetNameSafe(AvatarActor));
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] world is null"));
		return nullptr;
	}

	const FVector SocketLocation = IMetropiaCombatInterface::Execute_GetCombatSocketLocation(
		AvatarActor,
		SocketTag);

#if ENABLE_DRAW_DEBUG
	// 임시 디버그: 코드가 계산한 실제 총구(소켓) 위치 확인용. 확인 끝나면 이 블록은 지울 것.
	// DrawDebugSphere(World, SocketLocation, 5.0f, 12, FColor::Red, false, 3.0f);
#endif

	FVector TargetLocation = ProjectileTargetLocation.IsNearlyZero()
		? SocketLocation + AvatarActor->GetActorForwardVector() * 5000.f
		: ProjectileTargetLocation;

	// 발동 순간에 받아 둔 조준점은 이미 옛 값이다. 빠르게 돌리며 쏘면(특히 미니건 뒤따르는 발) 레이저는
	// 지금 마우스를, 탄은 옛 마우스를 향해 서로 다른 방향으로 나갔다. 쏘는 이 순간의 조준점으로 다시 잡는다. ( KAN-787 )
	const AMetropiaCharacter* AimingCharacter = Cast<AMetropiaCharacter>(AvatarActor);
	if (AimingCharacter)
	{
		FVector LiveTargetLocation;
		if (AimingCharacter->GetMouseAimTargetLocation(LiveTargetLocation, AimHeightOffset))
		{
			TargetLocation = LiveTargetLocation;
		}
	}

	// 치명타 판정 구의 중심은 커서 지점 그대로 둔다. 가까운 조준에서 목표가 바뀌어도 판정은 크로스헤어 기준이다.
	const FVector CritZoneAimLocation = TargetLocation;

	// 레이저와 같은 점을 겨눈다. 커서까지의 거리 곡선으로 정한 각도로 커서 광선과 만나는 점이다. ( KAN-825, KAN-944 )
	// 커서를 못 읽으면(서버 등) 예전 근접 규칙으로 돌아간다.
	FVector CurvedTarget;
	if (AimingCharacter && AimingCharacter->GetCurvedMuzzleAimLocation(SocketLocation, CurvedTarget))
	{
		TargetLocation = CurvedTarget;
	}
	else
	{
		const float CloseAimRadius = AimingCharacter ? AimingCharacter->GetCloseAimRadius() : UMetropiaMathLibrary::DefaultCloseAimRadius;
		TargetLocation = UMetropiaMathLibrary::ResolveMuzzleAimTarget(
			TargetLocation, SocketLocation, AvatarActor->GetActorLocation(), AvatarActor->GetActorForwardVector(), CloseAimRadius);
	}

	FRotator Rotation = (TargetLocation - SocketLocation).Rotation();
	if (bOverridePitch) Rotation.Pitch = PitchOverride;

	// 탄은 레이저와 같은 방향으로 나가야 한다. ( KAN-698 )
	// 조준 중에는 몸통 회전이 커서를 늦게 따라오므로, 총이 아직 못 돌아간 각도까지 탄이
	// 날아가면 레이저가 거짓말을 하게 된다. 상체 오프셋이 덮는 만큼만 인정하고 나머지는 자른다.
	// 자를 것이 없으면(상체가 다 덮거나 조준 중이 아니면) 넣은 값이 그대로 나온다.
	if (const AMetropiaCharacter* AvatarCharacter = Cast<AMetropiaCharacter>(AvatarActor))
	{
		// 레이저와 똑같은 출처를 써야 탄과 레이저가 갈라지지 않는다. (UMetropiaMouseBeam::UpdateBeam 참고)
		Rotation.Yaw = AvatarCharacter->ClampAimYawToVisual(Rotation.Yaw);
	}

	// 파생 클래스가 발사 직전 회전을 보정할 수 있는 훅. 기본은 무보정. (SpreadRangedAttack이 탄 분산을 적용)
	Rotation = AdjustProjectileSpawnRotation(Rotation);

#if ENABLE_DRAW_DEBUG
	if (CVarMetropiaDebugShotAim.GetValueOnGameThread() != 0)
	{
		DrawDebugLine(World, SocketLocation, SocketLocation + Rotation.Vector() * 1500.f, FColor::Green, false, 0.5f, 0, 2.f);
		DrawDebugLine(World, SocketLocation, TargetLocation, FColor::Blue, false, 0.5f, 0, 1.f);
		if (!ProjectileTargetLocation.IsNearlyZero())
		{
			DrawDebugLine(World, SocketLocation, ProjectileTargetLocation, FColor::Yellow, false, 0.5f, 0, 1.f);
		}
	}
#endif

	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Ranged][SpawnProjectile] socketLocation=%s targetLocation=%s rotation=%s owner=%s instigator=%s"),
		// *SocketLocation.ToString(),
		// *TargetLocation.ToString(),
		// *Rotation.ToString(),
		// *GetNameSafe(GetOwningActorFromActorInfo()),
		// *GetNameSafe(Cast<APawn>(GetOwningActorFromActorInfo())));

	FTransform SpawnTransform;
	SpawnTransform.SetLocation(AdjustProjectileSpawnLocation(SocketLocation, Rotation));
	SpawnTransform.SetRotation(Rotation.Quaternion());

	// BeginPlay 전에 필요한 데이터를 세팅하기 위해 지연 생성. 쉬고 있는 투사체가 있으면 그것을 다시 쓴다. ( 261020 )
	UMetropiaProjectilePoolSubsystem* ProjectilePool = World->GetSubsystem<UMetropiaProjectilePoolSubsystem>();
	AMetropiaProjectile* projectile = ProjectilePool
		? ProjectilePool->AcquireDeferred(ProjectileClass, SpawnTransform, GetOwningActorFromActorInfo(), Cast<APawn>(GetOwningActorFromActorInfo()))
		: World->SpawnActorDeferred<AMetropiaProjectile>(
			ProjectileClass,
			SpawnTransform,
			GetOwningActorFromActorInfo(),
			Cast<APawn>(GetOwningActorFromActorInfo()),
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn
			);

	if (!projectile)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] SpawnActorDeferred failed"));
		return nullptr;
	}

	projectile->DamageEffectParams = MakeDamageEffectParamsFromClassDefaults(nullptr, bOverridePitch, PitchOverride);

	// 사격 시점의 치명타 존(크로스헤어 사격범위)과 치명타 데미지 배율을 투사체에 주입한다.
	// 중심은 조준점, 반지름/배율은 장착 무기 CritZone Fragment 값(없으면 DefaultCritZone).
	const FInv_WeaponCritZoneFragment& CritZone = GetEffectiveCritZone();
	// 치명타는 우클릭 조준 중에 쏜 탄만 판정한다. 반지름 0이면 투사체의 IsInsideCritZone이 항상 false다. ( 261029 )
	const float CritZoneRadius = (AimingCharacter && AimingCharacter->IsRangedAiming()) ? CritZone.GetCritZoneRadius() : 0.f;
	projectile->CritZoneCenter = CritZoneAimLocation;
	projectile->CritZoneRadius = CritZoneRadius;
	projectile->CriticalDamageMultiplier = CritZone.GetCriticalDamageMultiplier();

	// 무기별 트레이서/피격 이펙트. 비어 있으면 투사체 BP 값 그대로다. BeginPlay 전에 넣어야 트레이서가 바뀐다.
	projectile->TracerEffectOverride = TracerEffect;
	projectile->HitEffectOverride = HitEffect;
	projectile->HitEffectScale = HitEffectScale;
	// 데미지 숫자 분산 표시 설정. 데미지 UI가 투사체(SourceObject)에서 읽는다. ( 261021 : KAN-1025 )
	projectile->DamageNumberSplit = DamageNumberSplit;
	// Assign before launch: an immediate overlap can apply damage.
	projectile->ShotDamageState = ShotDamageState;

#if ENABLE_DRAW_DEBUG
	// 디버깅용: 사격 때마다 판정 구를 표시한다. 표시 여부/유지 시간은 어빌리티가 관리한다. (Shipping 빌드에서는 컴파일 제외)
	if (bDebugDrawCritZone)
	{
		// DrawDebugSphere(World, TargetLocation, CritZoneRadius, 16, FColor::Yellow, false, CritZoneDebugDrawDuration);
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

	if (ProjectilePool)
	{
		ProjectilePool->LaunchProjectile(projectile, SpawnTransform);
	}
	else
	{
		projectile->FinishSpawning(SpawnTransform);
	}
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][SpawnProjectile] spawned projectile=%s"), *GetNameSafe(projectile));
	return projectile;
}

void UMetropiaRangedAttack::SpawnProjectile(const FVector& ProjectileTargetLocation, const FGameplayTag& SocketTag,
	bool bOverridePitch, float PitchOverride)
{
	if (SpawnProjectileInternal(ProjectileTargetLocation, SocketTag, bOverridePitch, PitchOverride))
	{
		DecreaseAmmoCount();
	}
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
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] dataCount=%d extracted=%s targetBeforeFallback=%s"), DataHandle.Num(), *MetropiaRangedAttackNotify::BoolString(bExtractedTarget), *TargetLocation.ToString());
	if (!bExtractedTarget)
	{
		if (const AActor* AvatarActor = GetAvatarActorFromActorInfo())
		{
			TargetLocation = AvatarActor->GetActorLocation() + AvatarActor->GetActorForwardVector() * 5000.f;
		}
	}

	CachedTargetLocation = TargetLocation;
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] cachedTarget=%s"), *CachedTargetLocation.ToString());

	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo());
	if (!MetropiaCharacter || !MetropiaCharacter->Implements<UMetropiaCombatInterface>())
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][TargetData] avatar is not valid MetropiaCombatInterface avatar=%s"), *GetNameSafe(GetAvatarActorFromActorInfo()));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	// 사격할 때 캐릭터를 조준 지점으로 돌리지 않는다. ( 260917 : KAN-477 )
	// FaceTargetLocation은 SetActorRotation으로 보간 없이 즉시 스냅시켜서, 쏠 때마다
	// 캐릭터가 툭툭 튀어 보였다. 탄은 총구에서 조준 지점을 향해 회전을 따로 계산하므로
	// (SpawnProjectile 참고) 이 호출을 빼도 조준한 자리에 그대로 맞는다.
	// 캐릭터가 마우스를 보는 것은 평소의 조준 회전이 담당한다.

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag MontageTag = AttackMontageTag.IsValid() ? AttackMontageTag : GameplayTags.Montage_Attack_4;
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(MetropiaCharacter, MontageTag);
	if (!MontageTagContainer.Montage)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] montage found tag=%s montage=%s socketTag=%s"), *MontageTag.ToString(), *GetNameSafe(MontageTagContainer.Montage), *MetropiaRangedAttackNotify::TagString(MontageTagContainer.SocketTag));

	const float MontagePlayRate = FMath::Max(0.01f, GetAttackMontagePlayRate());
	// OnInterrupted가 OnCompleted가 되지 않아도 나갈 수 있게 설정
	UAbilityTask_PlayMontageAndWait* MontageTask =
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this,
			NAME_None,
			MontageTagContainer.Montage,
			MontagePlayRate,
			NAME_None,
			true,
			1.f,
			0.f,
			true);
	if (!MontageTask)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][TargetData] MontageTask is null"));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	// 연발(fireOnce=false) 무기는 블렌드 아웃 시작만으로 끝내면 마지막 발사 노티파이보다 먼저 끝날 수 있어
	// (KAN-186: 3연발 몽타주가 짧아 블렌드 아웃이 3번째 노티파이 직전에 시작), 완전히 끝날 때까지 기다린다.
	if (ShouldFireOnlyOncePerActivation())
	{
		MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnRangedMontageFinished);
	}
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
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][TargetData] active montage instance id=%d"), CurrentMontageInstanceID);
	}
	else
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][TargetData] active montage instance not found montage=%s"), *GetNameSafe(MontageTagContainer.Montage));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	BindMontageDelegates(AnimInstance);

	// 조준하지 않고 쏘더라도 발사와 동시에 조준 자세가 나오도록 한다 (KAN-420).
	// 이 함수의 나머지 조기 반환(AnimInstance 널 체크, 몽타주 인스턴스 조회 실패)을 모두 통과한 뒤이므로,
	// 몽타주가 실제로 재생을 시작하지 못하는 경로에서는 이 호출에 도달하지 않는다.
	MetropiaCharacter->BeginFireAimPose();
}

void UMetropiaRangedAttack::OnRangedMontageFinished()
{
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][MontageFinished] active=%s ability=%s"), *MetropiaRangedAttackNotify::BoolString(IsActive()), *GetNameSafe(this));
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UMetropiaRangedAttack::OnDryFireInputReleased(float TimeHeld)
{
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DryFireReleased] timeHeld=%f active=%s"), TimeHeld, *MetropiaRangedAttackNotify::BoolString(IsActive()));
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UMetropiaRangedAttack::HandleProjectileSpawnNotify()
{
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][FireNotify] begin spawnedAlready=%s fireOnce=%s"), *MetropiaRangedAttackNotify::BoolString(bProjectileSpawnedForCurrentActivation), *MetropiaRangedAttackNotify::BoolString(ShouldFireOnlyOncePerActivation()));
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
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][FireNotify] spawning projectile at cached target=%s"), *CachedTargetLocation.ToString());
	
	SpawnProjectileAtCachedTarget();
}

FRotator UMetropiaRangedAttack::AdjustProjectileSpawnRotation(const FRotator& InRotation)
{
	return InRotation;
}

float UMetropiaRangedAttack::GetAttackMontagePlayRate() const
{
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent))
	{
		return DefaultAttackMontagePlayRate;
	}

	const FInv_ItemCatalogRow* CatalogRow = InventoryComponent->GetEquippedWeaponCatalogRow();

	return CatalogRow && CatalogRow->AttackSpeed > 0.0f
		? CatalogRow->AttackSpeed
		: DefaultAttackMontagePlayRate;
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
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Ranged][NotifyBegin] notify=%s payloadInstance=%d expectedInstance=%d currentMontage=%s"),
		// *NotifyName.ToString(),
		// BranchingPointNotifyPayload.MontageInstanceID,
		// CurrentMontageInstanceID,
		// *GetNameSafe(CurrentMontage.Get()));

	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][NotifyBegin] ignored invalid notify instance"));
		return;
	}

	if (NotifyName == MetropiaRangedAttackNotify::FireNotifyName)
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][NotifyBegin] fire notify matched"));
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
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][HasAmmo] inventory=%s result=%s"), *GetNameSafe(InventoryComponent), *MetropiaRangedAttackNotify::BoolString(bHasAmmo));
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
	const bool bHasEquippedRangedWeapon = IsValid(InventoryComponent) && IsValid(EquippedRangedWeapon);
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Ranged][HasEquippedRangedWeapon] inventory=%s equippedCount=%d equippedRangedWeapon=%s result=%s"),
		// *GetNameSafe(InventoryComponent),
		// EquippedCount,
		// *GetNameSafe(EquippedRangedWeapon),
		// *MetropiaRangedAttackNotify::BoolString(bHasEquippedRangedWeapon));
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

/**
 * @brief 탄창이 빈 상태에서 사격 입력이 들어왔을 때 자동 재장전을 요청한다.
 * @author 이창진
 * @return 재장전 어빌리티가 실제로 활성화되면 true
 * @details
 *		1. 무기별로 끌 수 있게 bAutoReloadOnEmptyMagazine으로 먼저 걸러낸다.
 *		2. 입력은 원래 로컬 컨트롤러에서 들어온다. 그쪽에서만 요청해야 R키를 누른 것과
 *		   경로가 같아지고, 서버 인스턴스가 중복으로 재장전을 요청하지 않는다.
 *		3. 채울 탄약이 있는지는 재장전 어빌리티가 쓰는 것과 같은 CanReloadEquippedWeapon으로
 *		   본다. 조건이 갈리면 "재장전이 걸린 줄 알고 공탄음을 건너뛰었는데 아무 일도 안 일어나는"
 *		   상태가 된다.
 *		4. 실제 활성화는 ASC의 입력 경로에 태운다. 그래야 State.Rolling 중 무시 같은
 *		   입력 정책까지 수동 재장전과 그대로 일치한다.
 * @note TAG : 자동 재장전 트리거 지점 ( KAN-612 )
 */
bool UMetropiaRangedAttack::TryStartAutoReloadOnEmptyMagazine()
{
	if (!bAutoReloadOnEmptyMagazine)
	{
		return false;
	}

	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	const APlayerController* PlayerController = ActorInfo ? ActorInfo->PlayerController.Get() : nullptr;
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return false;
	}

	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponentFromActorInfo(ActorInfo);
	if (!IsValid(InventoryComponent) || !InventoryComponent->CanReloadEquippedWeapon())
	{
		UE_LOG(
			LogGameplayTags,
			Warning,
			TEXT("[MetropiaGAS][Ranged][AutoReload] skipped inventory=%s canReload=%s"),
			*GetNameSafe(InventoryComponent),
			*MetropiaRangedAttackNotify::BoolString(IsValid(InventoryComponent) && InventoryComponent->CanReloadEquippedWeapon()));
		return false;
	}

	UMetropiaAbilitySystemComponent* MetropiaASC =
		Cast<UMetropiaAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo());
	if (!IsValid(MetropiaASC))
	{
		return false;
	}

	const bool bStarted = MetropiaASC->TryActivateAbilityAsInputPressed(UMetropiaReloadAbility::StaticClass());
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Ranged][AutoReload] request result=%s"),
		// *MetropiaRangedAttackNotify::BoolString(bStarted));
	return bStarted;
}

void UMetropiaRangedAttack::PlayDryFireSFX() const
{
	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	const APlayerController* PlayerController = ActorInfo ? ActorInfo->PlayerController.Get() : nullptr;
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DryFireSFX] skipped playerController=%s local=%s"), *GetNameSafe(PlayerController), *MetropiaRangedAttackNotify::BoolString(IsValid(PlayerController) && PlayerController->IsLocalController()));
		return;
	}

	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!IsValid(AvatarActor))
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Ranged][DryFireSFX] avatar is null"));
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Ranged][DryFireSFX] play sound avatar=%s sound=%s"), *GetNameSafe(AvatarActor), *MetropiaRangedAttackNotify::DryFireSoundId.ToString());
	
	// 
	
	UMetropiaSoundFunctionLibrary::PlaySFX(
		AvatarActor,
		MetropiaRangedAttackNotify::DryFireSoundId,
		FVector::ZeroVector);
}

bool UMetropiaRangedAttack::MatchesRequiredWeaponItemId(const FGameplayAbilityActorInfo* ActorInfo) const
{
	// 비워두면 아무 원거리 무기나 허용한다. 채워두면 그 ItemId를 든 동안에만 켜진다.
	// 같은 입력 태그(LMB)를 나눠 쓰는 무기별 사격 어빌리티를 가르는 장치다. ( 260917 : KAN-477 )
	if (RequiredWeaponItemId.IsNone())
	{
		return true;
	}

	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponentFromActorInfo(ActorInfo);
	return MatchesRequiredWeaponItemId(IsValid(InventoryComponent) ? InventoryComponent->GetEquippedRangedWeapon() : nullptr);
}

bool UMetropiaRangedAttack::MatchesRequiredWeaponItemId(const UInv_InventoryItem* EquippedWeapon) const
{
	if (RequiredWeaponItemId.IsNone())
	{
		return true;
	}

	const FInv_ItemIdentityFragment* IdentityFragment = IsValid(EquippedWeapon)
		? EquippedWeapon->GetItemManifest().GetFragmentOfType<FInv_ItemIdentityFragment>()
		: nullptr;

	return IdentityFragment && IdentityFragment->GetItemId() == RequiredWeaponItemId;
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

const FInv_WeaponCritZoneFragment& UMetropiaRangedAttack::GetEffectiveCritZone() const
{
	// 장착 아이템은 소수라 조회 비용을 무시하고 캐싱 없이 매번 최신값을 훑는다. (GetEffectiveRecoil과 동일 패턴)
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (IsValid(InventoryComponent))
	{
		for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
		{
			if (!IsValid(EquippedItem))
			{
				continue;
			}

			if (const FInv_WeaponCritZoneFragment* CritZoneFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponCritZoneFragment>())
			{
				return *CritZoneFragment;
			}
		}
	}

	return DefaultCritZone;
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

float UMetropiaRangedAttack::GetCurrentSpreadAngle() const
{
	float SpreadAngle = GetDecayedSpreadAngle();

	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Aiming))
	{
		SpreadAngle *= GetEffectiveRecoil().GetAimingSpreadMultiplier();
	}

	return SpreadAngle;
}

const FInv_WeaponRecoilFragment& UMetropiaRangedAttack::GetEffectiveRecoil() const
{
	const UInv_InventoryComponent* Inventory = GetOwnerInventoryComponent();
	const UInv_InventoryItem* Weapon = IsValid(Inventory) ? Inventory->GetEquippedRangedWeapon() : nullptr;
	const FInv_WeaponRecoilFragment* Recoil = IsValid(Weapon)
		? Weapon->GetItemManifest().GetFragmentOfType<FInv_WeaponRecoilFragment>() : nullptr;
	return Recoil ? *Recoil : DefaultRecoil;
}

void UMetropiaRangedAttack::AddRecoil(float Magnitude)
{
	const FInv_WeaponRecoilFragment& Recoil = GetEffectiveRecoil();
	SpreadAngleAtLastRecoil = FMath::Min(GetDecayedSpreadAngle() + Recoil.GetSpreadAnglePerShot() * Magnitude, Recoil.GetMaxSpreadAngle());

	const UInv_InventoryComponent* Inventory = GetOwnerInventoryComponent();
	LastRecoilWeapon = IsValid(Inventory) ? Inventory->GetEquippedRangedWeapon() : nullptr;
	const UWorld* World = GetWorld();
	LastRecoilTime = World ? World->GetTimeSeconds() : 0.0;
}

float UMetropiaRangedAttack::GetDecayedSpreadAngle() const
{
	const FInv_WeaponRecoilFragment& Recoil = GetEffectiveRecoil();
	const UWorld* World = GetWorld();
	const UInv_InventoryComponent* Inventory = GetOwnerInventoryComponent();
	const UInv_InventoryItem* Weapon = IsValid(Inventory) ? Inventory->GetEquippedRangedWeapon() : nullptr;
	if (!World || LastRecoilTime < 0.0 || LastRecoilWeapon.Get() != Weapon)
	{
		return Recoil.GetBaseSpreadAngle();
	}

	// ponytail: 틱/타이머 대신 조회 시점에 경과 시간으로 감쇠를 지연 계산한다
	const double ElapsedSeconds = World->GetTimeSeconds() - LastRecoilTime;
	const float RecoveredAngle = SpreadAngleAtLastRecoil - Recoil.GetRecoveryAnglePerSecond() * static_cast<float>(ElapsedSeconds);
	return FMath::Max(Recoil.GetBaseSpreadAngle(), RecoveredAngle);
}
