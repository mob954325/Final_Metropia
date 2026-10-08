/*
* [260702] 반동 탄 분산 계산이 포함된 원거리 공격 Ability 신규 작성 (MetropiaWeaponSpreadAbility 대체)
* @date 2026-07-02
*/

#include "MetropiaSpreadRangedAttack.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"

UMetropiaSpreadRangedAttack::UMetropiaSpreadRangedAttack()
{
}

float UMetropiaSpreadRangedAttack::GetCurrentSpreadAngle() const
{
	float SpreadAngle = GetDecayedSpreadAngle();

	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Aiming))
	{
		SpreadAngle *= GetEffectiveRecoil().GetAimingSpreadMultiplier();
	}

	return SpreadAngle;
}

UMetropiaSpreadRangedAttack* UMetropiaSpreadRangedAttack::FindOnActor(const AActor* Actor)
{
	if (!IsValid(Actor))
		return nullptr;
	
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Actor));
	if (!IsValid(AbilitySystemComponent))
	{
		return nullptr;
	}

	// FindAbilitySpecFromClass는 클래스 완전 일치만 찾으므로 BP 파생 클래스까지 캐스팅으로 검색한다
	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (UMetropiaSpreadRangedAttack* SpreadAttack = Cast<UMetropiaSpreadRangedAttack>(Spec.GetPrimaryInstance()))
		{
			return SpreadAttack;
		}
	}

	return nullptr;
}

const FInv_WeaponRecoilFragment& UMetropiaSpreadRangedAttack::GetEffectiveRecoil() const
{
	// ponytail: 조회할 때마다 장착 무기를 훑는다. 장착 아이템은 소수라 비용 무시 가능, 캐싱 없이 항상 최신값.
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
				return *RecoilFragment;
			}
		}
	}

	return DefaultRecoil;
}

FRotator UMetropiaSpreadRangedAttack::AdjustProjectileSpawnRotation(const FRotator& InRotation)
{
	// 이번 발사는 누적 전 분산으로 나가고, 반동은 다음 발사부터 반영된다
	const FRotator SpreadRotation = MakeSpreadShotDirection(InRotation.Vector()).Rotation();
	AddRecoil(1.0f);
	return SpreadRotation;
}

FVector UMetropiaSpreadRangedAttack::MakeSpreadShotDirection(const FVector& BaseDirection) const
{
	const FInv_WeaponRecoilFragment& Recoil = GetEffectiveRecoil();
	const float SpreadAngle = GetCurrentSpreadAngle();
	const FVector Axis = BaseDirection.GetSafeNormal();
	if (SpreadAngle <= 0.0f || Axis.IsNearlyZero())
	{
		return BaseDirection;
	}

	// 현재 분산도가 Base~Max 사이 어디쯤인지(0~1)에 비례해 콘 안쪽 제외 비율을 키운다
	const float MaxProximity = (Recoil.GetMaxSpreadAngle() > Recoil.GetBaseSpreadAngle())
		? FMath::Clamp((GetDecayedSpreadAngle() - Recoil.GetBaseSpreadAngle()) / (Recoil.GetMaxSpreadAngle() - Recoil.GetBaseSpreadAngle()), 0.0f, 1.0f)
		: 0.0f;
	const float MinRangeRatio = MaxProximity * FMath::Clamp(Recoil.GetMinSpreadRangeRatio(), 0.0f, 1.0f);

	// 오프셋 각을 [최소 비율 ~ 100%] 띠에서 뽑고, 원주 방향은 균등 랜덤으로 돌린다
	const float OffsetAngleRad = FMath::DegreesToRadians(SpreadAngle) * FMath::FRandRange(MinRangeRatio, 1.0f);
	const float AzimuthRad = FMath::FRandRange(0.0f, 2.0f * PI);

	FVector PerpAxis = FVector::CrossProduct(Axis, FVector::UpVector);
	if (PerpAxis.IsNearlyZero())
	{
		PerpAxis = FVector::CrossProduct(Axis, FVector::RightVector);
	}
	PerpAxis.Normalize();

	const FVector TiltedDirection = Axis.RotateAngleAxisRad(OffsetAngleRad, PerpAxis);
	const FVector SpreadDirection = TiltedDirection.RotateAngleAxisRad(AzimuthRad, Axis);

	// 기준 방향 대비 이탈량을 월드 축별 배율로 스케일한다. (1,1,1)이면 배율 없이 그대로.
	const FVector ScaledOffset = (SpreadDirection - Axis) * Recoil.GetSpreadAxisScale();
	const FVector FinalDirection = (Axis + ScaledOffset).GetSafeNormal();
	return FinalDirection.IsNearlyZero() ? BaseDirection : FinalDirection;
}

void UMetropiaSpreadRangedAttack::AddRecoil(float Magnitude)
{
	const FInv_WeaponRecoilFragment& Recoil = GetEffectiveRecoil();
	SpreadAngleAtLastRecoil = FMath::Min(GetDecayedSpreadAngle() + Recoil.GetSpreadAnglePerShot() * Magnitude, Recoil.GetMaxSpreadAngle());

	const UWorld* World = GetWorld();
	LastRecoilTime = World ? World->GetTimeSeconds() : 0.0;
}

float UMetropiaSpreadRangedAttack::GetDecayedSpreadAngle() const
{
	const FInv_WeaponRecoilFragment& Recoil = GetEffectiveRecoil();
	const UWorld* World = GetWorld();
	if (!World)
	{
		return Recoil.GetBaseSpreadAngle();
	}

	// ponytail: 틱/타이머 대신 조회 시점에 경과 시간으로 감쇠를 지연 계산한다
	const double ElapsedSeconds = World->GetTimeSeconds() - LastRecoilTime;
	const float RecoveredAngle = SpreadAngleAtLastRecoil - Recoil.GetRecoveryAnglePerSecond() * static_cast<float>(ElapsedSeconds);
	return FMath::Max(Recoil.GetBaseSpreadAngle(), RecoveredAngle);
}
