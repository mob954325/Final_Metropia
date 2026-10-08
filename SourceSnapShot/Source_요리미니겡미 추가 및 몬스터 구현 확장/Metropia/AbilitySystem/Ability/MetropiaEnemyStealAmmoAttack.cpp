#include "MetropiaEnemyStealAmmoAttack.h"

#include "GameFramework/Pawn.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Player/MetropiaPlayerController.h"

/**
 * @brief 공격 대상의 인벤토리 컴포넌트를 확인하여 장착한 총의 총알과 인벤토리 총알을 제거합니다.
 * @author 이성호
 * @param TargetActor 공격 대상
 * @details 1. GetEquippedRangedWeapon를 통해 원거리 무기를 가져옵니다.
 *			2. 해당 무기의 FInv_WeaponAmmoFragment의 ConsumeLoadedAmmo를 통해서 총알을 제거합니다.
 *			3. 만약 무기의 총알이 TargetAmmoCount보다 적다면 남은 수만큼 인벤토리에서 Server_ConsumeItem를 호출하여 총알을 제거합니다.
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
	FGameplayTag AmmoItemType = FGameplayTag::EmptyTag;
	int32 RemainingAmmoCount = TargetAmmoCount;	
	
	if (!IsValid(EquippedWeapon))
	{		
		for (UInv_InventoryItem* Item : TargetInventoryComponent->GetAllItems())
		{
			if (!IsValid(Item))
			{
				continue;
			}

			const FGameplayTag ItemType = Item->GetItemManifest().GetItemType();
			if (ItemType.MatchesTag(AmmunitionRootTag))
			{
				AmmoItemType = ItemType;
				break;
			}
		}
	}
	else
	{
		FInv_WeaponAmmoFragment* AmmoFragment = EquippedWeapon->GetItemManifestMutable().GetFragmentOfTypeMutable<FInv_WeaponAmmoFragment>();
		if (!AmmoFragment || !AmmoFragment->IsValidRangedWeapon())
		{
			return;
		}

		const int32 LoadedAmmoToConsume = FMath::Min(AmmoFragment->GetLoadedAmmoCount(), RemainingAmmoCount);
		if (LoadedAmmoToConsume > 0)
		{
			if (!AmmoFragment->ConsumeLoadedAmmo(LoadedAmmoToConsume))
			{
				return;
			}

			RemainingAmmoCount -= LoadedAmmoToConsume;
			TargetInventoryComponent->OnItemChanged.Broadcast(EquippedWeapon);
		}

		AmmoItemType = AmmoFragment->GetAmmoItemType();
	}
	
	while (RemainingAmmoCount > 0)
	{
		UInv_InventoryItem* InventoryAmmo = TargetInventoryComponent->FindFirstItemByType(AmmoItemType);
		if (!IsValid(InventoryAmmo))
		{
			break;
		}

		TargetInventoryComponent->Server_ConsumeItem(InventoryAmmo);
		--RemainingAmmoCount;
	}

	if (RemainingAmmoCount < TargetAmmoCount)
	{
		TargetPlayerController->ForceNetUpdate();
	}
}
