/*
* [261030] 반동 계산을 공통 베이스로 이동하고 중복 누적 방지
* @date 2026-10-30
*/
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
#include "Upgrade/Inv_ItemCatalogTypes.h"

UMetropiaSpreadRangedAttack::UMetropiaSpreadRangedAttack()
{
	DefaultRecoil = FInv_WeaponRecoilFragment();
}

FRotator UMetropiaSpreadRangedAttack::AdjustProjectileSpawnRotation(const FRotator& InRotation)
{
	// 이번 발사는 누적 전 분산으로 나가고, 반동은 다음 발사부터 반영된다
	const FRotator SpreadRotation = MakeSpreadShotDirection(InRotation.Vector()).Rotation();
	// [261030] 반동 누적은 성공한 격발 뒤 공통 경로에서 처리한다.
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

