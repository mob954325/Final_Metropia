#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "MetropiaUpgradeItemDetailWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMetropiaUpgradeButtonClicked);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetropiaUpgradeDetailIconHovered, FName, ItemId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetropiaUpgradeDetailIconUnhovered, FName, ItemId);

struct FInv_ItemCatalogRow;
struct FInv_ItemManifest;
class UImage;
class UHorizontalBox;
class UScrollBox;
class UButton;
class UTextBlock;
class UInv_InventoryItem;
class UTexture2D;
/**
 * @brief		아이템 디테일 내용을 보여주는 위젯
 * @authors		이창진, 강성근
 */
UCLASS()
class METROPIA_API UMetropiaUpgradeItemDetailWidget : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintAssignable, Category = "Metropia|Upgrade")
	FOnMetropiaUpgradeButtonClicked OnUpgradeButtonClicked;

	UPROPERTY(BlueprintAssignable, Category = "Metropia|Upgrade")
	FOnMetropiaUpgradeDetailIconHovered OnItemIconHovered;

	UPROPERTY(BlueprintAssignable, Category = "Metropia|Upgrade")
	FOnMetropiaUpgradeDetailIconUnhovered OnItemIconUnhovered;

	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void SetItemDetail(FName ItemId);
	
	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void SetInventoryItemDetail(const UInv_InventoryItem* InventoryItem);

	void SetItemDetailFromManifest(const FInv_ItemManifest& ItemManifest, FName FallbackItemId, const FText& FallbackDescription = FText::GetEmpty());
	void SetItemDetailFromCatalogRow(const FInv_ItemCatalogRow& ItemRow, const FText& OverrideDescription = FText::GetEmpty());

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

private:
	UFUNCTION()
	void HandleUpgradeButtonClicked();

	void ApplyDetailText(const FText& NameText, const FText& TypeText, const FText& EffectText, int32 MaxStackCount, const FText& DescriptionText, const FText& DetectPositionText, UTexture2D* IconTexture);
	void ClearDetailText();
	void UpdateItemIconHover(bool bNewHovered);
	
private:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_Name;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_Type;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_ItemIconImage;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> Button_Upgrade;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UScrollBox> ScrollBox_EffectTextScrollBox;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_EffectText;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UHorizontalBox> HorizontalBox_StackTextContainer;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_MaxStackText;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_MaxStackCountText;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UScrollBox> ScrollBox_DescriptionScrollBox;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_DescriptionText;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_DetectPosition;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_Description;

	FName CurrentDetailItemId = NAME_None;
	bool bItemIconHovered = false;
};
