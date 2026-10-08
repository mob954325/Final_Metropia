// By Gorange

#pragma once

#include "CoreMinimal.h"
#include "Metropia/UI/Business/Data/Item.h"
#include "CommonUserWidget.h"
#include "CommonQuickSlot.generated.h"

class UCommonActionWidget;
class UTextBlock;
class UProgressBar;
class UImage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuickSlotItemUsedSignature, FName, ItemName);

/**
 * 퀵슬롯 위젯입니다.
 */
UCLASS()
class METROPIA_API UCommonQuickSlot : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> ItemIconImage;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UProgressBar> CoolDownProgressBar;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> ItemCountText;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UCommonActionWidget> CommonActionWidget;

public:
	UFUNCTION(BlueprintCallable, Category = "QuickSlot")
	void SetItemData(const FItemData& InItemData, UObject* InItemObject);

	UFUNCTION(BlueprintPure, Category = "QuickSlot")
	FItemData GetItemData() const { return ItemData; }

	UFUNCTION(BlueprintCallable, Category = "QuickSlot")
	void UseItem();

	UFUNCTION(BlueprintCallable, Category = "QuickSlot")
	void SetCoolDownRatio(float InCoolDownRatio);

	UFUNCTION()
	void OnItemCountChanged(int32 NewItemCount);

	UPROPERTY(BlueprintAssignable, Category = "QuickSlot")
	FOnQuickSlotItemUsedSignature OnQuickSlotItemUsed;

private:
	void RefreshItemData();
	void RefreshItemCountText();

private:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuickSlot", meta = (AllowPrivateAccess = "true"))
	FItemData ItemData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "QuickSlot", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UObject> ItemObject = nullptr;
};
