/**
* @class : 경영 인벤토리의 아이템슬롯을 표현하는 ObjectListEntry 입니다.
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "Containers/Ticker.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "BusinessItemSlot.generated.h"

class UBusinessItemDetailWidget;
class UBusinessItemWrapperBase;
class UTextBlock;
class UImage;
class UTexture2D;

UCLASS()
class METROPIA_API UBusinessItemSlot : public UCommonButtonBase, public IUserObjectListEntry
{
	GENERATED_BODY()
	
protected:
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnPressed() override;
	virtual void NativeOnReleased() override;
	virtual void NativeDestruct() override;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> ItemIcon;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemCount;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> CountBG;
	
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Hover;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Bubble_Shrink;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Bubble_Expansion;

public:
	void NativeOnListItemObjectSet(UObject* ListItemObject) override;

	void SetItemVisual(UTexture2D* IconTexture, int32 ItemCount);

	void SetCountBoxHide(bool Value);

	void PlayItemCountChangedAnimation(int32 PreviousCount, int32 NewCount);
	
private:
	void PlayHoverAnimation();
	void ReverseHoverAnimation();
	void BeginItemDrag();
	void CompleteItemDrag();
	bool TickItemDrag(float DeltaTime);
	void UpdateDragVisualPosition() const;
	FVector2D GetCursorScreenPosition() const;
	bool IsLeftMouseButtonDown() const;
	void KeepAliveDuringDrag();
	void ReleaseDragKeepAlive();

	UPROPERTY(Transient)
	TObjectPtr<UBusinessItemWrapperBase> ItemObject;

	UPROPERTY(Transient)
	TObjectPtr<UBusinessItemWrapperBase> ActiveDragItem;

	UPROPERTY(Transient)
	TObjectPtr<UBusinessItemSlot> DragVisualWidget;

	FTSTicker::FDelegateHandle DragTickerHandle;
	int32 DragTickCount = 0;
	bool bIsDraggingItem = false;
	bool bConsumedItemForDrag = false;
	bool bKeepAliveDuringDrag = false;
	bool bIsCountBoxHide = false;
};
