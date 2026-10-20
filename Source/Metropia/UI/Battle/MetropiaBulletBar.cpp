/**
 * @class : HUD에 있는 남은 탄환 바입니다.
 * @authors : 이창진
*/
#include "MetropiaBulletBar.h"
#include "Components/TextBlock.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Player/MetropiaPlayerController.h"

void UMetropiaBulletBar::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshBulletBar();
}

void UMetropiaBulletBar::NativeDestruct()
{
	UnbindInventoryDelegates();
	LastDisplayedBulletCount = INDEX_NONE;
	LastDisplayedMagazineSize = INDEX_NONE;
	LastDisplayedReserveAmmo = INDEX_NONE;

	Super::NativeDestruct();
}

void UMetropiaBulletBar::SetOwnerPlayerController(AMetropiaPlayerController* InPlayerController)
{
	OwnerPlayerController = InPlayerController;
	SetInventoryComponent(IsValid(InPlayerController) ? InPlayerController->GetPlayerInventoryComponent() : nullptr);
}

void UMetropiaBulletBar::SetInventoryComponent(UInv_InventoryComponent* InInventoryComponent)
{
	if (InventoryComponent == InInventoryComponent)
	{
		RefreshBulletBar();
		return;
	}

	UnbindInventoryDelegates();

	InventoryComponent = InInventoryComponent;

	BindInventoryDelegates();
	RefreshBulletBar();
}

int32 UMetropiaBulletBar::GetBulletCount() const
{
	if (!IsValid(InventoryComponent))
	{
		return 0;
	}

	return InventoryComponent->GetEquippedWeaponLoadedAmmoCount();
}

FGameplayTag UMetropiaBulletBar::GetCurrentAmmoItemType() const
{
	if (!IsValid(InventoryComponent))
	{
		return FGameplayTag::EmptyTag;
	}

	for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
	{
		if (!IsValid(EquippedItem))
		{
			continue;
		}

		const FInv_WeaponAmmoFragment* AmmoFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponAmmoFragment>();
		if (AmmoFragment && AmmoFragment->IsValidRangedWeapon())
		{
			return AmmoFragment->GetAmmoItemType();
		}
	}

	return FGameplayTag::EmptyTag;
}

float UMetropiaBulletBar::GetBulletPercent() const
{
	const int32 EquippedMagazineSize = IsValid(InventoryComponent) ? InventoryComponent->GetEquippedWeaponMagazineSize() : 0;
	const int32 DisplayMax = EquippedMagazineSize > 0 ? EquippedMagazineSize : MaxDisplayedBulletCount;
	return DisplayMax > 0
		? FMath::Clamp(static_cast<float>(GetBulletCount()) / static_cast<float>(DisplayMax), 0.f, 1.f)
		: 0.f;
}

// 기존 폰트 정보 전체 복사
// Size만 변경
// 다시 적용
void UMetropiaBulletBar::SetFontSize(float FontSize)
{
	if (!IsValid(TextBlock_Bullet))
	{
		return;
	}
	
	FSlateFontInfo FontInfo = TextBlock_Bullet->GetFont();
	FontInfo.Size = FMath::Max(1, FMath::RoundToInt(FontSize));
	TextBlock_Bullet->SetFont(FontInfo);
}

void UMetropiaBulletBar::SetFontTextContent(FText TextContent)
{
	if (!IsValid(TextBlock_Bullet)) return;
	TextBlock_Bullet->SetText(TextContent);
}

void UMetropiaBulletBar::NativePreConstruct()
{
	Super::NativePreConstruct();
	SetFontSize(TextFontSize);
}

void UMetropiaBulletBar::BindInventoryDelegates()
{
	if (!IsValid(InventoryComponent))
	{
		return;
	}

	InventoryComponent->OnItemAdded.AddDynamic(this, &UMetropiaBulletBar::HandleInventoryItemAdded);
	InventoryComponent->OnItemRemoved.AddDynamic(this, &UMetropiaBulletBar::HandleInventoryItemRemoved);
	InventoryComponent->OnItemChanged.AddDynamic(this, &UMetropiaBulletBar::HandleInventoryItemChanged);
	InventoryComponent->OnItemEquipped.AddDynamic(this, &UMetropiaBulletBar::HandleInventoryItemChanged);
	InventoryComponent->OnItemUnequipped.AddDynamic(this, &UMetropiaBulletBar::HandleInventoryItemChanged);
	InventoryComponent->OnStackChange.AddDynamic(this, &UMetropiaBulletBar::HandleInventoryStackChanged);
	InventoryComponent->OnSwitchedToBaseWeapon.AddDynamic(this, &UMetropiaBulletBar::HandleInventoryItemChanged);
	BindItemStackDelegates();
}

void UMetropiaBulletBar::UnbindInventoryDelegates()
{
	if (!IsValid(InventoryComponent))
	{
		return;
	}

	UnbindItemStackDelegates();
	InventoryComponent->OnItemAdded.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryItemAdded);
	InventoryComponent->OnItemRemoved.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryItemRemoved);
	InventoryComponent->OnItemChanged.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryItemChanged);
	InventoryComponent->OnItemEquipped.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryItemChanged);
	InventoryComponent->OnItemUnequipped.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryItemChanged);
	InventoryComponent->OnStackChange.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryStackChanged);
	InventoryComponent->OnSwitchedToBaseWeapon.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryItemChanged);
}

void UMetropiaBulletBar::BindItemStackDelegates()
{
	if (!IsValid(InventoryComponent))
	{
		return;
	}

	for (UInv_InventoryItem* Item : InventoryComponent->GetAllItems())
	{
		if (IsValid(Item))
		{
			Item->OnStackCountChanged.AddUniqueDynamic(this, &UMetropiaBulletBar::HandleInventoryItemStackCountChanged);
		}
	}
}

void UMetropiaBulletBar::UnbindItemStackDelegates()
{
	if (!IsValid(InventoryComponent))
	{
		return;
	}

	for (UInv_InventoryItem* Item : InventoryComponent->GetAllItems())
	{
		if (IsValid(Item))
		{
			Item->OnStackCountChanged.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryItemStackCountChanged);
		}
	}
}

/**
 * @brief 예비 탄약을 포함한 탄약 표기를 만든다.
 * @details KAN-611로 탄약이 무기 안으로 들어가면서, 탄창만 보여주면 무기가 실제로 들고 있는
 *			양을 알 수 없게 됐다. 탄창 8발짜리가 총 32발을 들고 있어도 "8 / 8"로 보이고,
 *			기본 권총의 무한 탄약도 드러나지 않는다. 그래서 탄창 뒤에 예비를 덧붙인다.
 *			무기를 들고 있지 않으면 예비를 붙이지 않는다. ( 260910 : KAN-611 )
 * @update [260914] KAN-667에 따라 추가된 Reserve Ammo표시를 삭제합니다. 주석처리합니다
 */
FString UMetropiaBulletBar::BuildAmmoText(int32 BulletCount, int32 DisplayMax) const
{
	FString AmmoText = FString::Printf(TEXT("%d / %d"), BulletCount, DisplayMax);
	// if (!bShowReserveAmmo || !IsValid(InventoryComponent) ||
	// 	!IsValid(InventoryComponent->GetEquippedRangedWeapon()))
	// {
	// 	return AmmoText;
	// }

	// AmmoText += ReserveSeparator;
	// AmmoText += InventoryComponent->IsEquippedWeaponReserveInfinite()
	// 	? InfiniteReserveLabel
	// 	: FString::Printf(TEXT("%d"), InventoryComponent->GetEquippedWeaponReserveAmmoCount());
	return AmmoText;
}

void UMetropiaBulletBar::ReadEquippedAmmo(int32& OutLoadedAmmo, int32& OutMagazineSize, int32& OutReserveAmmo) const
{
	OutLoadedAmmo = 0;
	OutMagazineSize = 0;
	OutReserveAmmo = 0;

	const UInv_InventoryItem* EquippedWeapon = IsValid(InventoryComponent) ? InventoryComponent->GetEquippedRangedWeapon() : nullptr;
	const FInv_WeaponAmmoFragment* AmmoFragment = IsValid(EquippedWeapon)
		? EquippedWeapon->GetItemManifest().GetFragmentOfType<FInv_WeaponAmmoFragment>()
		: nullptr;
	if (!AmmoFragment)
	{
		return;
	}

	OutLoadedAmmo = AmmoFragment->GetLoadedAmmoCount();
	OutMagazineSize = AmmoFragment->GetMagazineSize();
	OutReserveAmmo = AmmoFragment->GetReserveAmmoCount();
}

/**
 * @brief 탄약 표시를 갱신한다. 인벤토리 이벤트(발사·재장전·장착·기본 무기 복귀·습득)가 부를 때만 돈다.
 * @details 예전에는 NativeTick이 매 프레임 장착 무기를 3번 찾았다(찾을 때마다 장착 목록 배열을 새로 만들고 인벤토리 전체를 훑는다).
 *			멀티플레이 때는 클라이언트의 탄약이 리플리케이션으로 이벤트 없이 바뀌어 감시가 필요했지만, 싱글에서는 탄약을 바꾸는
 *			모든 경로가 OnItemChanged / OnItemEquipped / OnItemRemoved / OnSwitchedToBaseWeapon을 방송한다. ( 261020 )
 */
void UMetropiaBulletBar::RefreshBulletBar()
{
	int32 BulletCount = 0;
	int32 EquippedMagazineSize = 0;
	int32 ReserveAmmo = 0;
	ReadEquippedAmmo(BulletCount, EquippedMagazineSize, ReserveAmmo);

	// 다른 아이템의 스택 변화 같은 무관한 이벤트에도 불린다. 보이는 값이 같으면 위젯을 건드리지 않는다.
	if (BulletCount == LastDisplayedBulletCount &&
		EquippedMagazineSize == LastDisplayedMagazineSize &&
		ReserveAmmo == LastDisplayedReserveAmmo)
	{
		return;
	}

	const int32 DisplayMax = EquippedMagazineSize > 0 ? EquippedMagazineSize : MaxDisplayedBulletCount;
	const float BulletPercent = DisplayMax > 0
		? FMath::Clamp(static_cast<float>(BulletCount) / static_cast<float>(DisplayMax), 0.f, 1.f)
		: 0.f;

	if (ProgressBar_Bullet)
	{
		ProgressBar_Bullet->SetPercent(BulletPercent);
	}

	if (TextBlock_Bullet)
	{
		TextBlock_Bullet->SetText(FText::FromString(BuildAmmoText(BulletCount, DisplayMax)));
	}

	LastDisplayedBulletCount = BulletCount;
	LastDisplayedMagazineSize = EquippedMagazineSize;
	LastDisplayedReserveAmmo = ReserveAmmo;
}

void UMetropiaBulletBar::HandleInventoryItemAdded(UInv_InventoryItem* Item)
{
	if (IsValid(Item))
	{
		Item->OnStackCountChanged.AddUniqueDynamic(this, &UMetropiaBulletBar::HandleInventoryItemStackCountChanged);
	}

	RefreshBulletBar();
}

void UMetropiaBulletBar::HandleInventoryItemRemoved(UInv_InventoryItem* Item)
{
	if (IsValid(Item))
	{
		Item->OnStackCountChanged.RemoveDynamic(this, &UMetropiaBulletBar::HandleInventoryItemStackCountChanged);
	}

	RefreshBulletBar();
}

void UMetropiaBulletBar::HandleInventoryItemChanged(UInv_InventoryItem* Item)
{
	RefreshBulletBar();
}

void UMetropiaBulletBar::HandleInventoryItemStackCountChanged(UInv_InventoryItem* Item, int32 NewStackCount)
{
	RefreshBulletBar();
}

void UMetropiaBulletBar::HandleInventoryStackChanged(const FInv_SlotAvailabilityResult& Result)
{
	RefreshBulletBar();
}
