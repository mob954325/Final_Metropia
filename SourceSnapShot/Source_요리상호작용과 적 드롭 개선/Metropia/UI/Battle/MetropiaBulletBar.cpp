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

void UMetropiaBulletBar::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const int32 BulletCount = GetBulletCount();
	const int32 MagazineSize = IsValid(InventoryComponent)
		? InventoryComponent->GetEquippedWeaponMagazineSize()
		: 0;

	if (BulletCount != LastDisplayedBulletCount ||
		MagazineSize != LastDisplayedMagazineSize)
	{
		RefreshBulletBar();
	}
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

void UMetropiaBulletBar::RefreshBulletBar()
{
	const int32 BulletCount = GetBulletCount();
	const int32 EquippedMagazineSize = IsValid(InventoryComponent) ? InventoryComponent->GetEquippedWeaponMagazineSize() : 0;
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
		TextBlock_Bullet->SetText(FText::FromString(
			FString::Printf(TEXT("%d / %d"), BulletCount, DisplayMax)));
	}

	LastDisplayedBulletCount = BulletCount;
	LastDisplayedMagazineSize = EquippedMagazineSize;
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
