#include "BusinessItemSlot.h"
#include "BusinessInventory.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessItemWrapperBase.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessIngredientWrapper.h"
#include "../Kettle/MetropiaKettleWidget.h"
#include "Components/Image.h"
#include "Components/ListViewBase.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/SlateBrush.h"
#include "Animation/WidgetAnimation.h"

namespace
{
	UBusinessInventory* FindBusinessInventoryFromWrapper(const UBusinessItemWrapperBase* ItemWrapper)
	{
		if (!IsValid(ItemWrapper))
		{
			return nullptr;
		}

		UListViewBase* OwningListView = ItemWrapper->GetOwningListView();
		return IsValid(OwningListView) ? OwningListView->GetTypedOuter<UBusinessInventory>() : nullptr;
	}
}

void UBusinessItemSlot::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	// 슬롯 표시와 드래그 시작은 공통 Wrapper 기준으로 처리합니다.
	ItemObject = Cast<UBusinessItemWrapperBase>(ListItemObject);
	if (IsValid(ItemObject))
	{
		SetItemVisual(ItemObject->GetItemIconTexture(), ItemObject->GetItemCount());
	}
}

void UBusinessItemSlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	PlayHoverAnimation();

	if (!IsValid(ItemObject))
	{
		return;
	}

	if (UBusinessInventory* BusinessInventory = FindBusinessInventoryFromWrapper(ItemObject))
	{
		BusinessInventory->HandleItemSlotHovered(ItemObject->GetItemRowName());
	}
}

void UBusinessItemSlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	ReverseHoverAnimation();

	if (!IsValid(ItemObject))
	{
		return;
	}

	if (UBusinessInventory* BusinessInventory = FindBusinessInventoryFromWrapper(ItemObject))
	{
		BusinessInventory->HandleItemSlotUnhovered(ItemObject->GetItemRowName());
	}
}

void UBusinessItemSlot::NativeOnPressed()
{
	Super::NativeOnPressed();

	BeginItemDrag();
}

void UBusinessItemSlot::NativeOnReleased()
{
	Super::NativeOnReleased();

	CompleteItemDrag();
}

void UBusinessItemSlot::NativeDestruct()
{
	if (!bIsDraggingItem && DragTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(DragTickerHandle);
		DragTickerHandle.Reset();
	}

	if (IsValid(ItemObject))
	{
		if (UBusinessInventory* BusinessInventory = FindBusinessInventoryFromWrapper(ItemObject))
		{
			BusinessInventory->HandleItemSlotUnhovered(ItemObject->GetItemRowName());
		}
	}

	Super::NativeDestruct();
}

void UBusinessItemSlot::SetItemVisual(UTexture2D* IconTexture, const int32 ItemCountValue)
{
	if (IsValid(ItemIcon))
	{
		if (IsValid(IconTexture))
		{
			ItemIcon->SetBrushFromTexture(IconTexture);
		}
		else
		{
			ItemIcon->SetBrush(FSlateBrush());
		}
	}

	if (IsValid(ItemCount))
	{
		ItemCount->SetText(FText::FromString(FString::Printf(TEXT("x%d"), FMath::Max(0, ItemCountValue))));
	}
}

// 카운트박스 숨김설정
void UBusinessItemSlot::SetCountBoxHide(bool Value)
{
	if (bIsCountBoxHide != Value)
	{
		bIsCountBoxHide = Value;
		if (bIsCountBoxHide)
		{
			ItemCount->SetVisibility(ESlateVisibility::Hidden);
			CountBG->SetVisibility(ESlateVisibility::Hidden);
		}
		else
		{
			ItemCount->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			CountBG->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		
	}
}

void UBusinessItemSlot::PlayItemCountChangedAnimation(const int32 PreviousCount, const int32 NewCount)
{
	if (NewCount > PreviousCount)
	{
		if (IsValid(Bubble_Shrink.Get()))
		{
			StopAnimation(Bubble_Shrink.Get());
		}

		if (IsValid(Bubble_Expansion.Get()))
		{
			PlayAnimation(Bubble_Expansion.Get());
		}
	}
	else if (NewCount < PreviousCount)
	{
		if (IsValid(Bubble_Expansion.Get()))
		{
			StopAnimation(Bubble_Expansion.Get());
		}

		if (IsValid(Bubble_Shrink.Get()))
		{
			PlayAnimation(Bubble_Shrink.Get());
		}
	}
}

void UBusinessItemSlot::PlayHoverAnimation()
{
	if (IsValid(Hover.Get()))
	{
		PlayAnimation(Hover.Get());
	}
}

void UBusinessItemSlot::ReverseHoverAnimation()
{
	if (IsValid(Hover.Get()))
	{
		PlayAnimationReverse(Hover.Get());
	}
}

void UBusinessItemSlot::BeginItemDrag()
{
	if (bIsDraggingItem || !IsValid(ItemObject))
	{
		return;
	}

	if (ItemObject->GetItemCount() <= 0)
	{
		return;
	}

	ActiveDragItem = ItemObject;

	bIsDraggingItem = true;
	bConsumedItemForDrag = false;
	DragTickCount = 0;
	KeepAliveDuringDrag();

	SetItemVisual(ActiveDragItem->GetItemIconTexture(), ActiveDragItem->GetItemCount());

	DragVisualWidget = CreateWidget<UBusinessItemSlot>(GetOwningPlayer(), GetClass());
	if (IsValid(DragVisualWidget))
	{
		const FVector2D EntrySize = GetCachedGeometry().GetLocalSize();
		DragVisualWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		DragVisualWidget->SetItemVisual(ActiveDragItem->GetItemIconTexture(), 1);
		DragVisualWidget->AddToViewport(1000);
		DragVisualWidget->SetDesiredSizeInViewport(EntrySize);
		DragVisualWidget->SetCountBoxHide(true);
		UpdateDragVisualPosition();
	}

	if (!DragTickerHandle.IsValid())
	{
		DragTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateUObject(this, &ThisClass::TickItemDrag)
		);
	}
}

void UBusinessItemSlot::CompleteItemDrag()
{
	if (!bIsDraggingItem)
	{
		return;
	}

	bool bDroppedToKettle = false;
	UBusinessIngredientWrapper* ActiveDragIngredient = Cast<UBusinessIngredientWrapper>(ActiveDragItem);

	if (IsValid(ActiveDragIngredient) && IsValid(DragVisualWidget))
	{
		if (UMetropiaKettleWidget* TargetKettle = ActiveDragIngredient->GetTargetKettle())
		{
			// 드래그 중에는 인벤토리 갱신이 개입하지 않도록, 드롭 판정 시점에만 실제 수량을 차감한다.
			if (UBusinessInventory* BusinessInventory = FindBusinessInventoryFromWrapper(ActiveDragIngredient);
				IsValid(BusinessInventory) && BusinessInventory->RemoveItem(ActiveDragIngredient))
			{
				bConsumedItemForDrag = true;
				bDroppedToKettle = TargetKettle->TryDropIngredient(ActiveDragIngredient, GetCursorScreenPosition(), DragVisualWidget);
			}
		}
	}

	if (!bDroppedToKettle)
	{
		if (IsValid(DragVisualWidget))
		{
			DragVisualWidget->RemoveFromParent();
		}

		if (bConsumedItemForDrag && IsValid(ActiveDragIngredient))
		{
			if (UBusinessInventory* BusinessInventory = FindBusinessInventoryFromWrapper(ActiveDragIngredient))
			{
				BusinessInventory->RestoreItem(ActiveDragIngredient);
			}
			SetItemVisual(ActiveDragIngredient->GetItemIconTexture(), ActiveDragIngredient->GetItemCount());
		}
	}

	if (DragTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(DragTickerHandle);
		DragTickerHandle.Reset();
	}

	DragVisualWidget = nullptr;
	ActiveDragItem = nullptr;
	bIsDraggingItem = false;
	bConsumedItemForDrag = false;
	DragTickCount = 0;
	ReleaseDragKeepAlive();
}

bool UBusinessItemSlot::TickItemDrag(float DeltaTime)
{
	if (!bIsDraggingItem)
	{
		return false;
	}

	UpdateDragVisualPosition();

	++DragTickCount;
	if (DragTickCount > 1 && !IsLeftMouseButtonDown())
	{
		CompleteItemDrag();
		return false;
	}

	return true;
}

void UBusinessItemSlot::UpdateDragVisualPosition() const
{
	if (!IsValid(DragVisualWidget))
	{
		return;
	}

	const FVector2D MousePosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	FVector2D VisualSize = GetCachedGeometry().GetLocalSize();
	if (VisualSize.IsNearlyZero())
	{
		VisualSize = FVector2D(64.0f, 64.0f);
	}

	DragVisualWidget->SetPositionInViewport(MousePosition - VisualSize * 0.5f, false);
}

FVector2D UBusinessItemSlot::GetCursorScreenPosition() const
{
	if (FSlateApplication::IsInitialized())
	{
		return FSlateApplication::Get().GetCursorPos();
	}

	return FVector2D::ZeroVector;
}

bool UBusinessItemSlot::IsLeftMouseButtonDown() const
{
	bool bIsMouseDown = false;

	if (FSlateApplication::IsInitialized())
	{
		bIsMouseDown |= FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton);
	}

	if (const APlayerController* PlayerController = GetOwningPlayer())
	{
		bIsMouseDown |= PlayerController->IsInputKeyDown(EKeys::LeftMouseButton);
	}

	return bIsMouseDown;
}

void UBusinessItemSlot::KeepAliveDuringDrag()
{
	if (!IsRooted())
	{
		AddToRoot();
		bKeepAliveDuringDrag = true;
	}
}

void UBusinessItemSlot::ReleaseDragKeepAlive()
{
	if (bKeepAliveDuringDrag)
	{
		RemoveFromRoot();
		bKeepAliveDuringDrag = false;
	}
}
