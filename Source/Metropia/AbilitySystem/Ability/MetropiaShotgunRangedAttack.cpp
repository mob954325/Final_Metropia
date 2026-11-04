/*
* [261102] 전체 수평 퍼짐을 펠릿 수로 나눠 구역 중앙과 구역 내 랜덤 오프셋 적용
* @date 2026-11-02
*/
/*
* [261102] 샷건 펠릿 퍼짐을 월드 Z축 회전으로 제한해 중심 방향의 Z 성분 유지
* @date 2026-11-02
*/
/*
* [261102] Fragment 반동은 조준 원점에만 적용하고 펠릿 퍼짐은 GA 고정각 사용
* @date 2026-11-02
*/
/*
* [261030] 샷건과 미니건에 Fragment 기반 반동 누적과 회복 적용
* @date 2026-10-30
*/
#include "MetropiaShotgunRangedAttack.h"

#include "AbilitySystemComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/AbilitySystem/MetropiaShotDamageState.h"
#include "Metropia/Actor/Item/MetropiaProjectile.h"
#include "HAL/IConsoleManager.h"

UMetropiaShotgunRangedAttack::UMetropiaShotgunRangedAttack()
{
	// 맞히면 데미지 숫자를 3~4개로 나눠 보여 준다. 40이면 10~16 세 개(합 40). ( 261021 : KAN-1025 )
	DamageNumberSplit.Count = 3;
	DamageNumberSplit.MaxCount = 4;
	DamageNumberSplit.MinRatio = 0.25f;
	DamageNumberSplit.MaxRatio = 0.40f;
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

	// All pellets from this notify share one split-number presentation per target.
	// Assign before spawning: FinishSpawning/launch may immediately overlap a target.
	DamageNumberSplit.ShotPresentationId = FGuid::NewGuid();
	ShotDamageState = MakeShared<FMetropiaShotDamageState>();
	bProjectileSpawnedForCurrentActivation = true;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag SocketTag = ProjectileSocketTag.IsValid() ? ProjectileSocketTag : GameplayTags.CombatSocket_LeftHand;

	bool bSpawnedAny = false;
	// 펠릿 전체가 같은 반동 원점을 공유한다. 누적 반동은 격발 성공 뒤 한 번 더한다.
	ShotRecoilLocalDirection = MakeConeSpreadDirection(FVector::ForwardVector, GetCurrentSpreadAngle());
	const int32 PelletCount = FMath::Max(1, static_cast<int32>(NumOfSpawnedProjectiles));
	const float HalfAngle = GetEffectivePelletSpreadAngle();
	const float SectorWidth = (2.0f * HalfAngle) / static_cast<float>(PelletCount);
	const float RandomRadius = 0.5f * SectorWidth * FMath::Clamp(PelletSpreadRandomOffset, 0.0f, 1.0f);
	const IConsoleVariable* TraceVariable = IConsoleManager::Get().FindConsoleVariable(TEXT("Metropia.DebugShotgunDamage"));
	const bool bTraceShot = TraceVariable && TraceVariable->GetInt() != 0;
	if (bTraceShot)
	{
		UE_LOG(LogTemp, Display, TEXT("[SGTrace][Fire] Shot=%s Ability=%s Pellets=%d Base=%.2f Spread=%.2f"),
			*DamageNumberSplit.ShotPresentationId.ToString(), *GetClass()->GetPathName(), PelletCount, GetResolvedDamage(), HalfAngle);
	}
	for (int32 PelletIndex = 0; PelletIndex < PelletCount; ++PelletIndex)
	{
		const float SectorCenter = -HalfAngle + (static_cast<float>(PelletIndex) + 0.5f) * SectorWidth;
		CurrentPelletSpreadYaw = SectorCenter + (RandomRadius > 0.0f ? FMath::FRandRange(-RandomRadius, RandomRadius) : 0.0f);
		if (AMetropiaProjectile* Pellet = SpawnProjectileInternal(CachedTargetLocation, SocketTag))
		{
			bSpawnedAny = true;
			if (bTraceShot)
			{
				UE_LOG(LogTemp, Display, TEXT("[SGTrace][Spawn] Shot=%s Pellet=%s Base=%.2f Position=%s Direction=%s"),
					*DamageNumberSplit.ShotPresentationId.ToString(), *Pellet->GetName(), Pellet->DamageEffectParams.BaseDamage,
					*Pellet->GetActorLocation().ToCompactString(), *Pellet->GetActorForwardVector().ToCompactString());
			}
		}
		else if (bTraceShot) { UE_LOG(LogTemp, Display, TEXT("[SGTrace][SpawnFailed] Shot=%s Index=%d"), *DamageNumberSplit.ShotPresentationId.ToString(), PelletIndex); }
	}
	CurrentPelletSpreadYaw = 0.0f;

	if (bSpawnedAny)
	{
		// 노티파이 1회 = 탄창 1발 소모. 실제로 나가는 투사체 개수(펠릿 수)와는 무관하다.
		DecreaseAmmoCount();
	}
}

FRotator UMetropiaShotgunRangedAttack::AdjustProjectileSpawnRotation(const FRotator& InRotation)
{
	const FVector AimDirection = InRotation.Vector();
	const FVector RecoilOffset = InRotation.RotateVector(ShotRecoilLocalDirection) - AimDirection;
	const FVector ShotOriginDirection = (AimDirection + RecoilOffset * GetEffectiveRecoil().GetSpreadAxisScale()).GetSafeNormal();
	// 월드 수직축 주위로만 회전하므로 각 펠릿의 Z 성분은 조준 중심과 같다.
	return ShotOriginDirection.RotateAngleAxis(CurrentPelletSpreadYaw, FVector::UpVector).Rotation();
}

FVector UMetropiaShotgunRangedAttack::MakeConeSpreadDirection(const FVector& BaseDirection, float HalfAngleDegrees)
{
	const float SpreadAngle = FMath::Clamp(HalfAngleDegrees, 0.0f, 90.0f);
	const FVector Axis = BaseDirection.GetSafeNormal();
	if (SpreadAngle <= 0.0f || Axis.IsNearlyZero())
	{
		return BaseDirection;
	}

	// MetropiaSpreadRangedAttack::MakeSpreadShotDirection과 같은 축-각 콘 랜덤 기법이지만,
	// 반동 누적/감쇠 없이 항상 고정 반각(SpreadAngle) 안에서만 뽑는다.
	// [261030] 위 내용은 이전 동작이며, 현재는 누적/회복된 분산각을 사용한다.
	// [261102] 호출자가 정한 반각만 사용한다. 펠릿은 GA 고정각, 원점은 Fragment 반동각이다.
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
	return SpreadDirection;
}

float UMetropiaShotgunRangedAttack::GetEffectivePelletSpreadAngle() const
{
	// GetEffectiveRecoil()(MetropiaSpreadRangedAttack.cpp)과 같은 조회 패턴: 장착 무기의
	// FInv_WeaponRecoilFragment가 있으면 그 BaseSpreadAngle을, 없으면 DefaultPelletSpreadAngle을 쓴다.
	// 반동 누적/감쇠 관련 필드(MaxSpreadAngle 등)는 애초에 읽지 않으므로 각도 하나만 반환한다.
	// [261102] 위 Fragment 폴백 방식은 폐기했다. 펠릿 퍼짐은 GA에서만 지정한다.
	return FMath::Clamp(DefaultPelletSpreadAngle, 0.0f, 90.0f);
}

float UMetropiaShotgunRangedAttack::GetCurrentSpreadAngle() const
{
	const UInv_InventoryComponent* Inventory = GetOwnerInventoryComponent();
	const UInv_InventoryItem* Weapon = IsValid(Inventory) ? Inventory->GetEquippedRangedWeapon() : nullptr;
	if (IsValid(Weapon) && Weapon->GetItemManifest().GetFragmentOfType<FInv_WeaponRecoilFragment>())
	{
		return Super::GetCurrentSpreadAngle();
	}
	// Fragment가 없는 무기는 기존 샷건 폴백 설정을 유지한다.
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
