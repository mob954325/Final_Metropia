/*
* [261120] 아이템 상세 기본 문구 하드코딩 한국어를 NSLOCTEXT로 변경(다국어 지원)
* @date 2026-11-20
*/

#include "MetropiaUpgradeItemDetailWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Misc/Paths.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"


void UMetropiaUpgradeItemDetailWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(Button_Upgrade))
	{
		Button_Upgrade->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleUpgradeButtonClicked);
	}
}

void UMetropiaUpgradeItemDetailWidget::HandleUpgradeButtonClicked()
{
	OnUpgradeButtonClicked.Broadcast();
}

void UMetropiaUpgradeItemDetailWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!FSlateApplication::IsInitialized())
	{
		return;
	}

	const bool bIconHovered =
		IsValid(Image_ItemIconImage) &&
		Image_ItemIconImage->GetVisibility() != ESlateVisibility::Collapsed &&
		!CurrentDetailItemId.IsNone() &&
		Image_ItemIconImage->GetCachedGeometry().IsUnderLocation(FSlateApplication::Get().GetCursorPos());

	UpdateItemIconHover(bIconHovered);
}

FReply UMetropiaUpgradeItemDetailWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const bool bIconHovered =
		IsValid(Image_ItemIconImage) &&
		Image_ItemIconImage->GetVisibility() != ESlateVisibility::Collapsed &&
		!CurrentDetailItemId.IsNone() &&
		Image_ItemIconImage->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition());

	UpdateItemIconHover(bIconHovered);
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

void UMetropiaUpgradeItemDetailWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	UpdateItemIconHover(false);
}

void UMetropiaUpgradeItemDetailWidget::SetItemDetail(FName ItemId)
{
	if (ItemId.IsNone())
	{
		ClearDetailText();
		return;
	}

	UpdateItemIconHover(false);
	CurrentDetailItemId = ItemId;
	ApplyDetailText(
		FText::FromName(ItemId),
		NSLOCTEXT("MetropiaItem", "TypeFallback", "타입"),
		FText::FromString(TEXT("Effect")),
		0,
		NSLOCTEXT("MetropiaItem", "DescriptionFallback", "아이템 내용"),
		NSLOCTEXT("MetropiaItem", "FoundLocationEmpty", "발견장소 : -"),
		nullptr
	);
}

void UMetropiaUpgradeItemDetailWidget::SetInventoryItemDetail(const UInv_InventoryItem* InventoryItem)
{
	if (!IsValid(InventoryItem))
	{
		ClearDetailText();
		return;
	}

	FName ItemId = NAME_None;
	if (const FInv_ItemIdentityFragment* IdentityFragment = InventoryItem->GetItemManifest().GetFragmentOfType<FInv_ItemIdentityFragment>())
	{
		ItemId = IdentityFragment->GetItemId();
	}

	SetItemDetailFromManifest(InventoryItem->GetItemManifest(), ItemId);
}

void UMetropiaUpgradeItemDetailWidget::SetItemDetailFromManifest(const FInv_ItemManifest& ItemManifest, FName FallbackItemId, const FText& FallbackDescription)
{
	UpdateItemIconHover(false);
	CurrentDetailItemId = FallbackItemId;

	FText NameText = FallbackItemId.IsNone()
		? NSLOCTEXT("MetropiaItem", "NameFallback", "이름")
		: FText::FromName(FallbackItemId);

	if (const FInv_ItemIdentityFragment* IdentityFragment =
		ItemManifest.GetFragmentOfType<FInv_ItemIdentityFragment>())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Detail Manifest Identity : ItemId=%s, DataType=%s, Tier=%d"),
			*IdentityFragment->GetItemId().ToString(),
			*IdentityFragment->GetDataType().ToString(),
			IdentityFragment->GetTier()
		);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Detail Manifest Identity : Missing"));
	}

	if (const FInv_TextFragment* NameFragment = UMetropiaBlueprintFunctionLibrary::FindTextFragmentByTagOrNull(ItemManifest, FragmentTags::ItemNameFragment))
	{
		NameText = NameFragment->GetText();

		UE_LOG(LogTemp, Warning,
			TEXT("Detail Manifest NameFragment : %s"),
			*NameText.ToString()
		);
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Detail Manifest NameFragment : Missing. Fallback=%s"),
			*FallbackItemId.ToString()
		);
	}
	

	if (const FInv_TextFragment* NameFragment = UMetropiaBlueprintFunctionLibrary::FindTextFragmentByTagOrNull(ItemManifest, FragmentTags::ItemNameFragment))
	{
		NameText = NameFragment->GetText();
	}

	int32 MaxStackCount = 0;
	if (const FInv_StackableFragment* StackableFragment = ItemManifest.GetFragmentOfType<FInv_StackableFragment>())
	{
		MaxStackCount = StackableFragment->GetMaxStackSize();
	}

	UTexture2D* IconTexture = nullptr;
	if (const FInv_ImageFragment* IconFragment = UMetropiaBlueprintFunctionLibrary::FindIconFragmentOrNull(ItemManifest))
	{
		IconTexture = IconFragment->GetIcon();
	}

	ApplyDetailText(
		NameText,
		UMetropiaBlueprintFunctionLibrary::MakeTypeText(ItemManifest),
		UMetropiaBlueprintFunctionLibrary::MakeEffectText(ItemManifest),
		MaxStackCount,
		UMetropiaBlueprintFunctionLibrary::MakeDescriptionText(ItemManifest, FallbackDescription),
		NSLOCTEXT("MetropiaItem", "FoundLocationEmpty", "발견장소 : -"),
		IconTexture
	);
}

void UMetropiaUpgradeItemDetailWidget::SetItemDetailFromCatalogRow(const FInv_ItemCatalogRow& ItemRow, const FText& OverrideDescription)
{
	UpdateItemIconHover(false);
	CurrentDetailItemId = ItemRow.ItemId;

	FText NameText = ItemRow.DisplayName.IsEmpty()
		? FText::FromName(ItemRow.ItemId)
		: ItemRow.DisplayName;

	FText DescriptionText = !OverrideDescription.IsEmpty()
		? OverrideDescription
		: ItemRow.Description;

	if (DescriptionText.IsEmpty())
	{
		DescriptionText = NSLOCTEXT("MetropiaItem", "DescriptionFallback", "아이템 내용");
	}

	UTexture2D* IconTexture = nullptr;
	if (!ItemRow.IconTexture.IsNull())
	{
		IconTexture = ItemRow.IconTexture.LoadSynchronous();
	}

	if (!IsValid(IconTexture))
	{
		IconTexture = UMetropiaBlueprintFunctionLibrary::LoadCatalogIconFromIconId(ItemRow.IconId);
	}

	if (!IsValid(IconTexture))
	{
		IconTexture = UMetropiaBlueprintFunctionLibrary::FindCatalogIconFromActorClass(ItemRow.ItemActorClass);
	}

	ApplyDetailText(
		NameText,
		UMetropiaBlueprintFunctionLibrary::MakeCatalogTypeText(ItemRow),
		UMetropiaBlueprintFunctionLibrary::MakeCatalogEffectText(ItemRow),
		ItemRow.MaxStackCount,
		DescriptionText,
		ItemRow.DropLocationText.IsEmpty() ? FText::FromString(TEXT("-")) : ItemRow.DropLocationText,
		IconTexture
	);
}

void UMetropiaUpgradeItemDetailWidget::ApplyDetailText(
	const FText& NameText,
	const FText& TypeText,
	const FText& EffectText,
	int32 MaxStackCount,
	const FText& DescriptionText,
	const FText& DetectPositionText,
	UTexture2D* IconTexture)
{
	if (IsValid(TextBlock_Name))
	{
		TextBlock_Name->SetText(NameText);
	}

	if (IsValid(TextBlock_Type))
	{
		TextBlock_Type->SetText(TypeText);
	}

	if (IsValid(TextBlock_EffectText))
	{
		TextBlock_EffectText->SetText(EffectText);
	}

	if (IsValid(TextBlock_MaxStackCountText))
	{
		TextBlock_MaxStackCountText->SetText(FText::AsNumber(MaxStackCount));
	}

	if (IsValid(TextBlock_DescriptionText))
	{
		TextBlock_DescriptionText->SetText(DescriptionText);
	}

	if (IsValid(TextBlock_DetectPosition))
	{
		TextBlock_DetectPosition->SetText(NSLOCTEXT("MetropiaItem", "FoundLocationLabel", "발견장소 :"));
	}

	if (IsValid(TextBlock_Description))
	{
		TextBlock_Description->SetText(DetectPositionText);
	}

	if (IsValid(Image_ItemIconImage))
	{
		if (IsValid(IconTexture))
		{
			Image_ItemIconImage->SetBrushFromTexture(IconTexture);
			Image_ItemIconImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Image_ItemIconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UMetropiaUpgradeItemDetailWidget::ClearDetailText()
{
	UpdateItemIconHover(false);
	CurrentDetailItemId = NAME_None;

	ApplyDetailText(
		NSLOCTEXT("MetropiaItem", "NameFallback", "이름"),
		NSLOCTEXT("MetropiaItem", "TypeFallback", "타입"),
		FText::FromString(TEXT("Effect")),
		0,
		NSLOCTEXT("MetropiaItem", "DescriptionFallback", "아이템 내용"),
		NSLOCTEXT("MetropiaItem", "FoundLocationEmpty", "발견장소 : -"),
		nullptr
	);
}

void UMetropiaUpgradeItemDetailWidget::UpdateItemIconHover(bool bNewHovered)
{
	if (bItemIconHovered == bNewHovered)
	{
		return;
	}

	bItemIconHovered = bNewHovered;

	if (CurrentDetailItemId.IsNone())
	{
		return;
	}

	if (bItemIconHovered)
	{
		OnItemIconHovered.Broadcast(CurrentDetailItemId);
	}
	else
	{
		OnItemIconUnhovered.Broadcast(CurrentDetailItemId);
	}
}
