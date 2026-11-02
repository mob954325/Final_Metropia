/*
* [261102] 미니건 발사음 ID 기본값(SFX_Pistol_Fire) 설정, 2번째 발 소리는 몽타주 노티파이로 처리
* @date 2026-11-02
*/
/*
* [261102] 미니건은 기존처럼 Fragment 반동각으로 개별 탄 분산 적용
* @date 2026-11-02
*/
/*
* [261030] 미니건 지연 연사에도 발사별 반동 누적
* @date 2026-10-30
*/
#include "MetropiaMinigunRangedAttack.h"

#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "TimerManager.h"

UMetropiaMinigunRangedAttack::UMetropiaMinigunRangedAttack()
{
	// 맞히면 데미지 숫자를 2개로 나눠 보여 준다. 20이면 6~14 두 개(합 20). ( 261021 : KAN-1025 )
	DamageNumberSplit.Count = 2;
	DamageNumberSplit.MaxCount = 2;
	DamageNumberSplit.MinRatio = 0.30f;
	DamageNumberSplit.MaxRatio = 0.70f;

	// 발사음은 몽타주 PlaySocketEffect 노티파이가 이 ID로 재생한다. GA에서 바꾸면 노티파이의 SoundName보다 우선한다. ( 261102 )
	FireSoundId = TEXT("SFX_Pistol_Fire");
}

void UMetropiaMinigunRangedAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// Super가 몽타주를 틀면서 GetAttackMontagePlayRate()를 읽으므로, 그 전에 쉬던 시간만큼 스핀을 내려 둔다.
	UpdateSpin(/*bNowFiring=*/true);

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UMetropiaMinigunRangedAttack::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	// 방금 끝난 사격 시간만큼 스핀을 올린다. 누르고 있으면 곧바로 다시 활성화되어 이어서 쌓인다.
	UpdateSpin(/*bNowFiring=*/false);
	ClearDelayedShots();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaMinigunRangedAttack::UpdateSpin(bool bNowFiring)
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;

	if (LastSpinUpdateTime >= 0.0)
	{
		const float Elapsed = static_cast<float>(FMath::Max(0.0, Now - LastSpinUpdateTime));
		SpinAlpha = bSpinFiring
			? SpinAlpha + Elapsed / SpinUpTime
			: SpinAlpha - Elapsed / SpinDownTime;
		SpinAlpha = FMath::Clamp(SpinAlpha, 0.0f, 1.0f);
	}

	LastSpinUpdateTime = Now;
	bSpinFiring = bNowFiring;
}

void UMetropiaMinigunRangedAttack::HandleProjectileSpawnNotify()
{
	if (ShouldFireOnlyOncePerActivation() && bProjectileSpawnedForCurrentActivation)
	{
		return;
	}

	// 탄 부족 처리는 UMetropiaShotgunRangedAttack::HandleProjectileSpawnNotify와 같다.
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

	const FGameplayTag SocketTag = ProjectileSocketTag.IsValid() ? ProjectileSocketTag : FMetropiaGameplayTags::Get().CombatSocket_LeftHand;
	// Capture before consuming the last round, which can immediately equip the pistol.
	UInv_InventoryComponent* ShotInventory = GetOwnerInventoryComponent();
	const TWeakObjectPtr<UInv_InventoryItem> ShotWeapon = IsValid(ShotInventory) ? ShotInventory->GetEquippedRangedWeapon() : nullptr;

	// 첫 발은 지금, 탄은 노티파이 1회당 1발 소모(샷건과 동일).
	if (SpawnProjectileInternal(CachedTargetLocation, SocketTag))
	{
		DecreaseAmmoCount();
	}

	// 나머지 발은 한 번 발사(몽타주 1회)에 걸리는 시간을 발 수로 나눠 고르게 뒤따르게 한다.
	const int32 ShotCount = FMath::Max(1, static_cast<int32>(NumOfSpawnedProjectiles));
	UWorld* World = GetWorld();
	const UAnimMontage* Montage = CurrentMontage.Get();
	if (ShotCount <= 1 || !World || !Montage)
	{
		return;
	}

	const float ShotInterval = Montage->GetPlayLength() / FMath::Max(0.01f, GetAttackMontagePlayRate());
	for (int32 ShotIndex = 1; ShotIndex < ShotCount; ++ShotIndex)
	{
		FTimerHandle& TimerHandle = DelayedShotTimers.AddDefaulted_GetRef();
		World->GetTimerManager().SetTimer(
			TimerHandle,
			FTimerDelegate::CreateWeakLambda(this, [this, SocketTag, ShotWeapon]()
			{
				if (IsActive())
				{
					if (SpawnProjectileInternal(CachedTargetLocation, SocketTag))
					{
						AddRecoil(1.0f);
						if (UInv_InventoryComponent* Inventory = GetOwnerInventoryComponent(); IsValid(Inventory) && ShotWeapon.IsValid())
						{
							Inventory->OnWeaponFired.Broadcast(ShotWeapon.Get());
						}
					}
				}
			}),
			ShotInterval * ShotIndex / ShotCount,
			false);
	}
}

void UMetropiaMinigunRangedAttack::ClearDelayedShots()
{
	if (UWorld* World = GetWorld())
	{
		for (FTimerHandle& TimerHandle : DelayedShotTimers)
		{
			World->GetTimerManager().ClearTimer(TimerHandle);
		}
	}
	DelayedShotTimers.Reset();
}

FRotator UMetropiaMinigunRangedAttack::AdjustProjectileSpawnRotation(const FRotator& InRotation)
{
	return MakeConeSpreadDirection(InRotation.Vector(), GetCurrentSpreadAngle()).Rotation();
}

float UMetropiaMinigunRangedAttack::GetAttackMontagePlayRate() const
{
	const float RateScale = FMath::Lerp(SpinUpStartRateScale, SpinUpMaxRateScale, SpinAlpha);
	return Super::GetAttackMontagePlayRate() * RateScale;
}

FVector UMetropiaMinigunRangedAttack::AdjustProjectileSpawnLocation(const FVector& InSocketLocation, const FRotator& InRotation)
{
	const bool bRightBarrel = bNextBarrelRight;
	bNextBarrelRight = !bNextBarrelRight;

	if (BarrelHalfSpacing <= 0.0f)
	{
		return InSocketLocation;
	}

	// 발사 방향의 수평 오른쪽 축. 피치가 섞이면 총구가 위아래로도 벌어지므로 요만 쓴다.
	const FVector RightAxis = FRotationMatrix(FRotator(0.0f, InRotation.Yaw, 0.0f)).GetUnitAxis(EAxis::Y);
	return InSocketLocation + RightAxis * (bRightBarrel ? BarrelHalfSpacing : -BarrelHalfSpacing);
}
