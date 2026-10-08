/**
* @class : 레시피인벤토리 위젯입니다
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Metropia/UI/Business/Data/BusinessItemDataBase.h"
#include "Metropia/UI/Business/Item/BusinessItem.h"
#include "CommonActivatableWidget.h"
#include "TimerManager.h"
#include "BusinessInventory.generated.h"

class UBusinessStorageController;
class UCommonTileView;
class UBusinessIngredientWrapper;
class UBusinessItemWrapperBase;
class UMetropiaKettleWidget;
class UBusinessItemDetailWidget;
class UBusinessItemSlot;

UCLASS()
class METROPIA_API UBusinessInventory : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category = "Recipe|Inventory")
	void RefreshIngredientItemsFromStoreComponent();

	UFUNCTION(BlueprintCallable, Category = "Recipe|Inventory")
	void SetKettleWidget(UMetropiaKettleWidget* InKettleWidget);

	bool RemoveItem(UBusinessItemWrapperBase* ItemObject);
	bool RestoreItem(UBusinessItemWrapperBase* ItemObject);
	void HandleItemSlotHovered(FName RowName);
	void HandleItemSlotUnhovered(FName RowName);

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCommonTileView> CommonTileView;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

	// 생성할 아이템 디테일 위젯
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UBusinessItemDetailWidget> ItemDetailWidget;

	// 아이템 디테일 위젯이 마우스 커서를 가리지 않도록 띄울 위치 보정값입니다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	FVector2D ItemDetailWidgetMouseOffset = FVector2D(24.0f, 24.0f);
	
private:
	UFUNCTION()
	void HandleBusinessItemChanged(FBusinessItem BusinessItem);

	UBusinessItemDetailWidget* GetOrCreateItemDetailWidget();
	UBusinessItemWrapperBase* FindItemWrapper(FName RowName) const;
	UBusinessItemSlot* FindItemSlotWidget(UBusinessItemWrapperBase* ItemObject) const;
	bool HasDepletedItemWrapper() const;
	void ApplyItemCountChange(UBusinessItemWrapperBase* ItemObject, int32 NewCount, bool bPlayAnimation);
	void RemoveItemDetailWidget();
	void UpdateItemDetailWidgetPosition() const;
	void RegisterStoreComponent();
	void BindStoreComponent();
	void UnbindStoreComponent();
	void ApplyStorageDataAsset(UBusinessItemWrapperBase* ItemObject);
	void RequestDeferredInventoryRefresh();
	void ClearDeferredInventoryRefreshTimer();
	void ClearViewItems();
	void CreateOrUpdateIngredientViewItem(const FBusinessItem& BusinessItem, const FBusinessIngredientData& IngredientData);
	void CreateOrUpdateFoodViewItem(const FBusinessItem& BusinessItem, const FBusinessFoodData& FoodData);
	void RefreshInventoryView() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBusinessItemWrapperBase>> ItemWrappers;

	UPROPERTY(Transient)
	TObjectPtr<UBusinessItemDetailWidget> ActiveItemDetailWidget;

	FName HoveredItemRowName = NAME_None;
	
	UPROPERTY(Transient)
	TWeakObjectPtr<UMetropiaKettleWidget> KettleWidget;

	UPROPERTY(Transient)
	TWeakObjectPtr<UBusinessStorageController> StoreComponent;

	FTimerHandle DeferredInventoryRefreshTimerHandle;
};
