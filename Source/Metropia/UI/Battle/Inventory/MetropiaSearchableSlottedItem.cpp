/*
* [260904] 아이템 서칭 시스템: 탐색 가능한 슬롯 아이템 위젯 신규 작성
*/

/**
 * @date	2026-09-04
 */

#include "MetropiaSearchableSlottedItem.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Items/Fragments/MetropiaItemSearchFragment.h"

float UMetropiaSearchableSlottedItem::CalculateSearchPlayRate(float AnimLength, float SearchTime)
{
	if (AnimLength <= KINDA_SMALL_NUMBER || SearchTime <= KINDA_SMALL_NUMBER)
	{
		return 1.0f;
	}

	return AnimLength / SearchTime;
}

void UMetropiaSearchableSlottedItem::NativeConstruct()
{
	Super::NativeConstruct();

	// UInv_InventoryGrid::CreateSlottedItem이 SetInventoryItem을 마친 뒤
	// AddSlottedItemToCanvas에서 캔버스에 붙이므로, 이 시점에는 아이템이 이미 물려 있다.
	ApplySearchVisual();
}

void UMetropiaSearchableSlottedItem::NativeOnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// 탐색 전에는 아이템 설명 툴팁을 띄우지 않는다. 탐색 전 정보 노출을 막기 위함이다.
	if (!IsSearched())
	{
		return;
	}

	Super::NativeOnMouseEnter(MyGeometry, MouseEvent);
}

const FMetropiaItemSearchFragment* UMetropiaSearchableSlottedItem::FindSearchFragment() const
{
	const UInv_InventoryItem* Item = GetInventoryItem();
	if (!IsValid(Item))
	{
		return nullptr;
	}

	return Item->GetItemManifest().GetFragmentOfType<FMetropiaItemSearchFragment>();
}

FMetropiaItemSearchFragment* UMetropiaSearchableSlottedItem::FindSearchFragmentMutable() const
{
	UInv_InventoryItem* Item = GetInventoryItem();
	if (!IsValid(Item))
	{
		return nullptr;
	}

	return Item->GetItemManifestMutable().GetFragmentOfTypeMutable<FMetropiaItemSearchFragment>();
}

bool UMetropiaSearchableSlottedItem::IsSearched() const
{
	const FMetropiaItemSearchFragment* Fragment = FindSearchFragment();

	// Fragment가 없으면 탐색 대상이 아니므로 이미 탐색된 것으로 본다.
	return Fragment ? Fragment->IsSearched() : true;
}

float UMetropiaSearchableSlottedItem::GetSearchTime() const
{
	const FMetropiaItemSearchFragment* Fragment = FindSearchFragment();
	return Fragment ? Fragment->GetSearchTime() : .0f;
}

void UMetropiaSearchableSlottedItem::BeginSearch()
{
	if (!IsValid(Animation_Searching))
	{
		return;
	}

	const float PlayRate = CalculateSearchPlayRate(Animation_Searching->GetEndTime(), GetSearchTime());
	PlayAnimation(Animation_Searching, 0.f, 1, EUMGSequencePlayMode::Forward, PlayRate);
}

void UMetropiaSearchableSlottedItem::CancelSearch()
{
	if (!IsValid(Animation_Searching))
	{
		return;
	}

	StopAnimation(Animation_Searching);
}

void UMetropiaSearchableSlottedItem::MarkSearched()
{
	if (FMetropiaItemSearchFragment* Fragment = FindSearchFragmentMutable())
	{
		Fragment->SetSearched(true);
	}
}

void UMetropiaSearchableSlottedItem::ApplySearchVisual()
{
	const bool bSearched = IsSearched();

	if (IsValid(Image_UnsearchedIcon))
	{
		Image_UnsearchedIcon->SetVisibility(bSearched ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	}

	if (IsValid(Image_ScanLine))
	{
		Image_ScanLine->SetVisibility(bSearched ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	}
	
	if (UImage* ItemIcon = GetImageIcon())
	{
		ItemIcon->SetVisibility(bSearched ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
	
	if (UTextBlock* StackCount = GetStackCount())
	{
		// 스택이 안 되는 아이템(무기 등)은 UpdateStackCount(0)이 숨겨 둔 상태를 유지해야 한다.
		// 여기서 Visible로 되돌리면 BP 기본 텍스트 "0"이 그대로 보인다.
		if (!IsStackable())
		{
			StackCount->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			StackCount->SetVisibility(bSearched ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
		}
	}
}
