#include "MetropiaShotgunRangedAttack.h"

#include "AbilitySystemComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

bool UMetropiaShotgunRangedAttack::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	if (RequiredWeaponItemId.IsNone())
	{
		return true;
	}

	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponentFromActorInfo(ActorInfo);
	const UInv_InventoryItem* EquippedWeapon = IsValid(InventoryComponent) ? InventoryComponent->GetEquippedRangedWeapon() : nullptr;
	const FInv_ItemIdentityFragment* IdentityFragment = IsValid(EquippedWeapon)
		? EquippedWeapon->GetItemManifest().GetFragmentOfType<FInv_ItemIdentityFragment>()
		: nullptr;

	return IdentityFragment && IdentityFragment->GetItemId() == RequiredWeaponItemId;
}

void UMetropiaShotgunRangedAttack::HandleProjectileSpawnNotify()
{
	if (ShouldFireOnlyOncePerActivation() && bProjectileSpawnedForCurrentActivation)
	{
		return;
	}

	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (IsValid(AvatarActor) && AvatarActor->HasAuthority() && !HasAmmoForShot())
	{
		if (ShouldPlayDryFireSFX())
		{
			PlayDryFireSFX();
		}

		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	bProjectileSpawnedForCurrentActivation = true;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag SocketTag = ProjectileSocketTag.IsValid() ? ProjectileSocketTag : GameplayTags.CombatSocket_LeftHand;

	bool bSpawnedAny = false;
	const int32 PelletCount = FMath::Max(1, static_cast<int32>(NumOfSpawnedProjectiles));
	for (int32 PelletIndex = 0; PelletIndex < PelletCount; ++PelletIndex)
	{
		if (SpawnProjectileInternal(CachedTargetLocation, SocketTag))
		{
			bSpawnedAny = true;
		}
	}

	if (bSpawnedAny)
	{
		// 노티파이 1회 = 탄창 1발 소모. 실제로 나가는 투사체 개수(펠릿 수)와는 무관하다.
		DecreaseAmmoCount();
	}
}

FRotator UMetropiaShotgunRangedAttack::AdjustProjectileSpawnRotation(const FRotator& InRotation)
{
	const float SpreadAngle = GetCurrentSpreadAngle();
	const FVector Axis = InRotation.Vector().GetSafeNormal();
	if (SpreadAngle <= 0.0f || Axis.IsNearlyZero())
	{
		return InRotation;
	}

	// MetropiaSpreadRangedAttack::MakeSpreadShotDirection과 같은 축-각 콘 랜덤 기법이지만,
	// 반동 누적/감쇠 없이 항상 고정 반각(SpreadAngle) 안에서만 뽑는다.
	const float OffsetAngleRad = FMath::DegreesToRadians(SpreadAngle) * FMath::FRandRange(0.0f, 1.0f);
	const float AzimuthRad = FMath::FRandRange(0.0f, 2.0f * PI);

	FVector PerpAxis = FVector::CrossProduct(Axis, FVector::UpVector);
	if (PerpAxis.IsNearlyZero())
	{
		PerpAxis = FVector::CrossProduct(Axis, FVector::RightVector);
	}
	PerpAxis.Normalize();

	const FVector TiltedDirection = Axis.RotateAngleAxisRad(OffsetAngleRad, PerpAxis);
	const FVector SpreadDirection = TiltedDirection.RotateAngleAxisRad(AzimuthRad, Axis);
	return SpreadDirection.Rotation();
}

float UMetropiaShotgunRangedAttack::GetEffectivePelletSpreadAngle() const
{
	// GetEffectiveRecoil()(MetropiaSpreadRangedAttack.cpp)과 같은 조회 패턴: 장착 무기의
	// FInv_WeaponRecoilFragment가 있으면 그 BaseSpreadAngle을, 없으면 DefaultPelletSpreadAngle을 쓴다.
	// 반동 누적/감쇠 관련 필드(MaxSpreadAngle 등)는 애초에 읽지 않으므로 각도 하나만 반환한다.
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (IsValid(InventoryComponent))
	{
		for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
		{
			if (!IsValid(EquippedItem))
			{
				continue;
			}

			if (const FInv_WeaponRecoilFragment* RecoilFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponRecoilFragment>())
			{
				return RecoilFragment->GetBaseSpreadAngle();
			}
		}
	}

	return DefaultPelletSpreadAngle;
}

float UMetropiaShotgunRangedAttack::GetCurrentSpreadAngle() const
{
	float SpreadAngle = GetEffectivePelletSpreadAngle();

	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Aiming))
	{
		SpreadAngle *= GetEffectiveAimingSpreadMultiplier();
	}

	return SpreadAngle;
}

float UMetropiaShotgunRangedAttack::GetEffectiveAimingSpreadMultiplier() const
{
	// GetEffectivePelletSpreadAngle()과 같은 조회 패턴: 장착 무기의 FInv_WeaponRecoilFragment가
	// 있으면 그 AimingSpreadMultiplier를, 없으면 DefaultAimingSpreadMultiplier를 쓴다.
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (IsValid(InventoryComponent))
	{
		for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
		{
			if (!IsValid(EquippedItem))
			{
				continue;
			}

			if (const FInv_WeaponRecoilFragment* RecoilFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponRecoilFragment>())
			{
				return RecoilFragment->GetAimingSpreadMultiplier();
			}
		}
	}

	return DefaultAimingSpreadMultiplier;
}
