#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "UpgradeUpperTierItemSlotWidget.generated.h"

class UUpgradeUpperTierItemObjectData;
class UImage;
class UTextBlock;
class UWidgetAnimation;
/**
 *	@brief		상위 아이템 목록에 뜰 슬롯 위젯
 *	@details	UMetropiaUpgradeSpatial 클래스에 정의된 CommonListView_UpwardItemsListView에서
 *				리스트 엔트리의 엔트리 위젯 클래스에 들어갈 클래스 입니다. 
 */
UCLASS()
class METROPIA_API UUpgradeUpperTierItemSlotWidget : public UCommonUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnItemSelectionChanged(bool bIsSelected) override;

	void PlayCannotCraftAnimation();
	
private:
	void RefreshSelectedImage() const;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_SelectedImage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_ItemIcon;

	UPROPERTY()
	TObjectPtr<UUpgradeUpperTierItemObjectData> CachedItemData;
	
	UPROPERTY(meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Animation_SlotVibration;

	bool bHovered = false;
	bool bSelected = false;
};
