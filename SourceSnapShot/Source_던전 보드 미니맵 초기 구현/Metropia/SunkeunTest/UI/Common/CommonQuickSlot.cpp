#include "CommonQuickSlot.h"

#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Metropia/SunkeunTest/UI/Interface/UsableItemInterface.h"

// 아이템 갈아끼우기
void UCommonQuickSlot::SetItemData(const FItemData& InItemData, UObject* InItemObject)
{
	ItemData = InItemData;
	ItemObject = nullptr;

	// 사용 가능한 아이템인지 확인한 뒤 참조를 보관합니다.
	if (IsValid(InItemObject) && InItemObject->GetClass()->ImplementsInterface(UUsableItemInterface::StaticClass()))
	{
		ItemObject = InItemObject;
		RefreshItemData();
	}
}


// 아이템 사용
void UCommonQuickSlot::UseItem()
{
	if (!IsValid(ItemObject))
	{
		return;
	}

	// 실제 사용 처리 책임은 아이템 인터페이스 구현체가 가집니다.
	const bool bUseSucceeded = IUsableItemInterface::Execute_UseItem(ItemObject, ItemData);
	if (!bUseSucceeded)
	{
		return;
	}

	RefreshItemData();

	// 퀵슬롯 아이템 사용 이벤트 브로드캐스트
	OnQuickSlotItemUsed.Broadcast(ItemData.ItemName);
}

void UCommonQuickSlot::SetCoolDownRatio(float InCoolDownRatio)
{
	if (!CoolDownProgressBar)
	{
		return;
	}

	CoolDownProgressBar->SetPercent(FMath::Clamp(InCoolDownRatio, 0.0f, 1.0f));
}

void UCommonQuickSlot::OnItemCountChanged(int32 NewItemCount)
{
	ItemData.ItemCount = FMath::Max(0, NewItemCount);
	RefreshItemCountText();
}

void UCommonQuickSlot::RefreshItemData()
{
	if (ItemIconImage)
	{
		ItemIconImage->SetBrushFromTexture(ItemData.ItemIconTexture);
	}

	RefreshItemCountText();
}

void UCommonQuickSlot::RefreshItemCountText()
{
	if (!ItemCountText)
	{
		return;
	}

	ItemCountText->SetText(FText::AsNumber(ItemData.ItemCount));
}
