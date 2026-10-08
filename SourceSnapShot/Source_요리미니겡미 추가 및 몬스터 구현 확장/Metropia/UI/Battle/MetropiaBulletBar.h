/**
 * @class : HUD에 있는 남은 탄환 바입니다.
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "GameplayTagContainer.h"
#include "Types/Inv_GridTypes.h"
#include "MetropiaBulletBar.generated.h"

class UTextBlock;
class AMetropiaPlayerController;
class UInv_InventoryComponent;
class UInv_InventoryItem;

UCLASS()
class METROPIA_API UMetropiaBulletBar : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar_Bullet;
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Bullet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Bullet", meta=(ClampMin="1"))
	int32 MaxDisplayedBulletCount = 100;

	UFUNCTION(BlueprintCallable, Category="Metropia|Bullet")
	void SetOwnerPlayerController(AMetropiaPlayerController* InPlayerController);

	UFUNCTION(BlueprintCallable, Category="Metropia|Bullet")
	void SetInventoryComponent(UInv_InventoryComponent* InInventoryComponent);

	UFUNCTION(BlueprintPure, Category="Metropia|Bullet")
	int32 GetBulletCount() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Bullet")
	FGameplayTag GetCurrentAmmoItemType() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Bullet")
	float GetBulletPercent() const;

	UFUNCTION(BlueprintCallable, Category="Metropia|Bullet")
	void RefreshBulletBar();
	
	UFUNCTION(BlueprintCallable, Category="Metropia|Font")
	void SetFontSize(float FontSize);
	
	UFUNCTION(BlueprintCallable, Category="Metropia|Font")
	void SetFontTextContent(FText TextContent);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Font")
	float TextFontSize = 20.0f;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

private:
	UPROPERTY()
	TObjectPtr<AMetropiaPlayerController> OwnerPlayerController;

	UPROPERTY()
	TObjectPtr<UInv_InventoryComponent> InventoryComponent;

	int32 LastDisplayedBulletCount = INDEX_NONE;
	int32 LastDisplayedMagazineSize = INDEX_NONE;

	void BindInventoryDelegates();
	void UnbindInventoryDelegates();
	void BindItemStackDelegates();
	void UnbindItemStackDelegates();

	UFUNCTION()
	void HandleInventoryItemAdded(UInv_InventoryItem* Item);

	UFUNCTION()
	void HandleInventoryItemRemoved(UInv_InventoryItem* Item);

	UFUNCTION()
	void HandleInventoryItemChanged(UInv_InventoryItem* Item);

	UFUNCTION()
	void HandleInventoryItemStackCountChanged(UInv_InventoryItem* Item, int32 NewStackCount);

	UFUNCTION()
	void HandleInventoryStackChanged(const FInv_SlotAvailabilityResult& Result);
};
