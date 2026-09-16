#include "MetropiaEnemyStealAmmoAttack.h"

#include "GameFramework/Pawn.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Player/MetropiaPlayerController.h"

/**
 * @brief 공격 대상이 장착한 총에서 탄약을 빼앗습니다.
 * @author 이성호
 * @param TargetActor 공격 대상
 * @details 1. GetEquippedRangedWeapon를 통해 원거리 무기를 가져옵니다.
 *			2. 탄창(ConsumeLoadedAmmo)에서 먼저 빼고, 모자라면 예비 탄약(ConsumeReserveAmmo)에서 뺍니다.
 *			3. 이 공격으로 탄약이 완전히 바닥나면 그 무기는 버려지고 기본 권총으로 되돌아갑니다.
 *
 *			[260910] KAN-611 : 탄약이 인벤토리 아이템에서 무기 내장으로 바뀌면서, 인벤토리에서
 *			총알 아이템을 찾아 소모하던 경로를 걷어냈습니다. 무기를 들고 있지 않으면 훔칠 탄약도 없습니다.
 *			무한 예비 무기(기본 권총)는 탄창만 털리고 예비는 줄지 않습니다 - 재장전하면 원래대로 돌아옵니다.
 */
void UMetropiaEnemyStealAmmoAttack::OnAttackToActor(AActor* TargetActor)
{
	Super::OnAttackToActor(TargetActor);

	if (!IsValid(TargetActor) || TargetAmmoCount <= 0)
	{
		return;
	}

	APawn* TargetPawn = Cast<APawn>(TargetActor);
	AMetropiaPlayerController* TargetPlayerController = IsValid(TargetPawn)
		? Cast<AMetropiaPlayerController>(TargetPawn->GetController())
		: nullptr;

	UInv_InventoryComponent* TargetInventoryComponent = IsValid(TargetPlayerController)
		? TargetPlayerController->GetPlayerInventoryComponent()
		: nullptr;
	if (!IsValid(TargetInventoryComponent))
	{
		return;
	}

	UInv_InventoryItem* EquippedWeapon = TargetInventoryComponent->GetEquippedRangedWeapon();
	if (!IsValid(EquippedWeapon))
	{
		return;
	}

	FInv_WeaponAmmoFragment* AmmoFragment =
		EquippedWeapon->GetItemManifestMutable().GetFragmentOfTypeMutable<FInv_WeaponAmmoFragment>();
	if (!AmmoFragment || !AmmoFragment->IsValidRangedWeapon())
	{
		return;
	}

	int32 RemainingAmmoCount = TargetAmmoCount;

	// 탄창부터 턴다. 당장 쏠 수 있는 탄이 줄어드는 쪽이 체감이 크다.
	const int32 LoadedAmmoToConsume = FMath::Min(AmmoFragment->GetLoadedAmmoCount(), RemainingAmmoCount);
	if (LoadedAmmoToConsume > 0 && AmmoFragment->ConsumeLoadedAmmo(LoadedAmmoToConsume))
	{
		RemainingAmmoCount -= LoadedAmmoToConsume;
	}

	// 탄창으로 모자란 몫은 예비에서 뺀다. 무한 예비 무기는 여기서 0을 돌려준다.
	RemainingAmmoCount -= AmmoFragment->ConsumeReserveAmmo(RemainingAmmoCount);

	const int32 StolenAmmoCount = TargetAmmoCount - RemainingAmmoCount;
	if (StolenAmmoCount <= 0)
	{
		return;
	}

	TargetInventoryComponent->OnItemChanged.Broadcast(EquippedWeapon);
	TargetPlayerController->ForceNetUpdate();

	// KAN-610 : 이 공격으로 특수무기가 완전히 바닥나면 그 자리에서 기본 권총으로 돌아간다.
	TargetInventoryComponent->HandleEquippedWeaponOutOfAmmo();
}
