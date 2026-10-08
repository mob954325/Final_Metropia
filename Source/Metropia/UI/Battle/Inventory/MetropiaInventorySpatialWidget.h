#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/Spatial/Inv_SpatialInventory.h"
#include "MetropiaInventorySpatialWidget.generated.h"

struct FInv_ItemCatalogRow;
class UDataTable;
class UInv_ItemDescription;
class UInv_InventoryItem;
class UMetropiaUpgradeSpatial;
class UTexture2D;
/**
 * @brief		인벤토리 공간을 정의하는 위젯. 
 * @details		플러그인의 UInv_SpatialInventory를 상속받는다
 * @authors		이창진
 */
UCLASS()
class METROPIA_API UMetropiaInventorySpatialWidget : public UInv_SpatialInventory
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual void OnItemHovered(UInv_InventoryItem* Item) override;
	
public:
	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void NotifyInventoryItemClicked(UInv_InventoryItem* ClickedItem);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void NotifyInventoryItemIdClicked(FName ClickedItemId);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	UMetropiaUpgradeSpatial* GetMetropiaUpgradeSpatial() { return WBP_MetropiaUpgradeSpatialWidget.Get();}
	
private:
	// [260727] 그리드에서 업그레이드 프리뷰 요청 시 업그레이드 위젯 표시/숨김 처리
	UFUNCTION()
	void HandleUpgradePreviewRequested(UInv_InventoryItem* Item);

	// [261001] 인벤토리 Visibility가 바뀔 때 호버 이탈 이벤트 누락으로 남은 아이템 설명창을 정리
	void HandleInventoryVisibilityChanged(ESlateVisibility InVisibility);
	void HideItemDescriptions();

	FName GetItemIdFromInventoryItem(const UInv_InventoryItem* InventoryItem) const;
	const FInv_ItemCatalogRow* FindItemCatalogRow(FName ItemId);
	const FInv_ItemCatalogRow* FindItemCatalogRowForItem(const UInv_InventoryItem* InventoryItem);
	void ApplyCatalogDescription(const UInv_InventoryItem* InventoryItem, UInv_ItemDescription* DescriptionWidget);
	UTexture2D* LoadCatalogIcon(const FInv_ItemCatalogRow& CatalogRow) const;
	void ApplyCatalogIconToDescription(FName ItemId, UInv_ItemDescription* DescriptionWidget);
	void ApplyCatalogIconToEquippedDescription(const UInv_InventoryItem* HoveredItem);

private:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UMetropiaUpgradeSpatial> WBP_MetropiaUpgradeSpatialWidget;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> ItemCatalogDataTable = nullptr;

	// [260727] 숨기기 전에 저장해 둔 업그레이드 위젯의 원래 Visibility
	ESlateVisibility UpgradeWidgetDefaultVisibility = ESlateVisibility::Visible;
};
