#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "TimerManager.h"
#include "MetropiaUpgradeSpatial.generated.h"

struct FInv_ItemManifest;
struct FInv_ItemCatalogRow;
class AActor;
class UBattleMainWidget;
class UDataTable;
class UInv_ItemComponent;
struct FInv_ItemUpgradeRecipeRow;
class UInv_InventoryComponent;
class UInv_InventoryItem;
class UCommonListView;
class UInv_ItemDescription;
class UMetropiaUpgradeItemDetailWidget;
class UMetropiaUpgradeTreeWidget;
class UTexture2D;
class UUpgradeUpperTierItemObjectData;
/**
 * @brief		업그레이드 창을 띄우는 위젯 
 * @authors		이창진, 강성근
 */
UCLASS()
class METROPIA_API UMetropiaUpgradeSpatial : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
	UMetropiaUpgradeSpatial(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void RefreshByItemId(FName ItemId);

	// [260727] 해당 아이템이 어떤 레시피의 SourceItemId(업그레이드 원본)인지 여부
	bool IsItemUpgradeSource(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category = "Metropia|Upgrade")
	UDataTable* GetItemCatalogDataTable() const { return ItemCatalogDataTable; }

	// 인벤토리에서 아이템을 클릭 했을 때 오른쪽 업그레이드 위젯을 업데이트 하는 함수. 여기가 업그레이드 위젯의 시작점
	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void RefreshByInventoryItem(UInv_InventoryItem* InventoryItem);

	UFUNCTION()
	void ShowHoveredItemDescription(FName ItemId);

	UFUNCTION()
	void HideHoveredItemDescription(FName ItemId);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Metropia|Upgrade")
	void BP_OnUpgradeProcessStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Metropia|Upgrade")
	void BP_OnUpgradeProcessFinished();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Metropia|Upgrade")
	int32 GetOwnedItemCount(FName ItemId) const;
	virtual int32 GetOwnedItemCount_Implementation(FName ItemId) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Metropia|Upgrade")
	FText GetItemDisplayName(FName ItemId) const;
	virtual FText GetItemDisplayName_Implementation(FName ItemId) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Metropia|Upgrade")
	int32 GetItemTier(FName ItemId) const;
	virtual int32 GetItemTier_Implementation(FName ItemId) const;

private:
	void RefreshUpwardItemList(FName SelectedItemId);
	void HandleUpwardItemClicked(UObject* ItemObject);

	UFUNCTION()
	void HandleTreeNodeClicked(FName ItemId);

	UFUNCTION()
	void HandleUpgradeButtonClicked();

	void RefreshDetailByItemId(FName ItemId);
	void RefreshDetailByRecipeRow(FName RecipeRowName, FName FallbackItemId);

	bool IsRecipeRelatedToItem(const FInv_ItemUpgradeRecipeRow& Recipe, FName ItemId) const;
	bool CanCraftRecipe(FName RecipeRowName, const FInv_ItemUpgradeRecipeRow& Recipe) const;
	void TryStartSelectedRecipeUpgrade();
	void StartUpgradeProcess(FName RecipeRowName);
	void UpdateUpgradeProcess();
	void CompleteUpgradeProcess();
	void CancelUpgradeProcess(bool bHideProcessWidget = true);
	void PlaySelectedUpperTierSlotFailAnimation();
	void RefreshCurrentUpgradeViewAfterInventoryChanged();
	void SetUpgradeInteractionLocked(bool bLocked);

	FName GetItemIdFromInventoryItem(const UInv_InventoryItem* InventoryItem) const;
	const FInv_ItemCatalogRow* FindItemCatalogRow(FName ItemId) const;
	const FInv_ItemUpgradeRecipeRow* FindRecipeRow(FName RecipeRowName) const;
	const FInv_ItemUpgradeRecipeRow* FindRecipeByResultItemId(FName ItemId) const;
	const UInv_ItemComponent* FindDefaultItemComponentByItemId(FName ItemId) const;
	const UInv_ItemComponent* FindDefaultItemComponentFromActorClass(TSubclassOf<AActor> ActorClass) const;
	UInv_InventoryItem* FindSourceItemForRecipe(const FInv_ItemUpgradeRecipeRow& Recipe) const;
	UTexture2D* GetItemIcon(FName ItemId) const;
	void FillObjectDataFromCatalog(class UUpgradeUpperTierItemObjectData* ListItem, const FInv_ItemCatalogRow& CatalogRow) const;
	void FillObjectDataFromManifest(class UUpgradeUpperTierItemObjectData* ListItem, const FInv_ItemManifest& Manifest) const;
	UInv_ItemDescription* GetHoveredItemDescription();
	void SetHoveredItemDescriptionSizeAndPosition(UInv_ItemDescription* Description) const;
	bool TryAssimilateDescriptionFromManifest(FName ItemId, UInv_ItemDescription* Description) const;
	bool TryApplyDescriptionFromCatalog(FName ItemId, UInv_ItemDescription* Description) const;
	void ApplyCatalogDescriptionText(
		UInv_ItemDescription* Description,
		const FText& NameText,
		const FText& TypeText,
		const FText& EffectText,
		int32 MaxStackCount,
		const FText& DescriptionText,
		UTexture2D* IconTexture
	) const;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade")
	TObjectPtr<UDataTable> UpgradeRecipeDataTable;

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade")
	TObjectPtr<UDataTable> ItemCatalogDataTable;

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade|Description")
	TSubclassOf<UInv_ItemDescription> ItemDescriptionClass;

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade|Description")
	FVector2D HoveredItemDescriptionRightSideOffset = FVector2D(24.0f, 12.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade|Description")
	float HoveredItemDescriptionViewportPadding = 8.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade|Description")
	bool bFlipHoveredItemDescriptionVertically = true;

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade|Description")
	bool bFlipHoveredItemDescriptionHorizontally = false;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UCommonListView> CommonListView_UpwardItemsListView;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UMetropiaUpgradeTreeWidget> WBP_MetropiaUpgradeTreeWidget;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UMetropiaUpgradeItemDetailWidget> WBP_MetropiaUpgradeItemDetailWidget;

	UPROPERTY()
	TObjectPtr<UInv_InventoryItem> CurrentInventoryItem = nullptr;

	UPROPERTY()
	TObjectPtr<UUpgradeUpperTierItemObjectData> CurrentSelectedUpperTierItem = nullptr;

	UPROPERTY()
	TObjectPtr<UInv_ItemDescription> HoveredItemDescription = nullptr;

	FName CurrentViewedItemId = NAME_None;
	FName CurrentSelectedRecipeRowName = NAME_None;
	FName PendingUpgradeRecipeRowName = NAME_None;
	FName HoveredDescriptionItemId = NAME_None;

	FTimerHandle UpgradeProcessTimerHandle;

	bool bUpgradeInProgress = false;
	float UpgradeProcessDuration = 0.0f;
	float UpgradeProcessElapsedTime = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade")
	float DefaultUpgradeProcessDuration = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Upgrade")
	float UpgradeProcessTickInterval = 0.05f;
};
