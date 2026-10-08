/**
 * @class : 위젯 블루프린트로 만들어 관리하기 위한 UBattleMainWidget 클래스입니다
 * @authors : 이창진
 */

// UPDATE 260514 : 부모클래스 UBaseWidget으로 변경
// UPDATE 260601 : WBP_PlayerHealthBar를 BindWidgetOptional로 추가. HUD에서 보여 줄 체력바입니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "../Overlay/BaseWidget.h"
#include "Styling/SlateBrush.h"
#include "BattleMainWidget.generated.h"

class UCanvasPanel;
class UImage;
class UMetropiaInventorySpatialWidget;
class UInv_HUDWidget;
class UInv_InventoryComponent;
class UInv_InventoryItem;
class UInv_LootWindow;
class UMetropiaBulletBar;
class UMetropiaCharacterHealthBar;
class UOverlay;
class UProgressBar;

UCLASS()
class METROPIA_API UBattleMainWidget : public UBaseWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Map;
	
	UPROPERTY(BlueprintReadWrite,meta=(BindWidgetOptional))
	TObjectPtr<UImage> Image_MapIcon;

	UFUNCTION(BlueprintPure, Category="Metropia|Attributes")
	float GetLocalPlayerHealth() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Attributes")
	float GetLocalPlayerMaxHealth() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Attributes")
	float GetLocalPlayerHealthPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Metropia|Process")
	void ShowProcessWaiting();

	UFUNCTION(BlueprintCallable, Category = "Metropia|Process")
	void UpdateProcessWaiting(float Percent, int32 RemainingSeconds);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Process")
	void HideProcessWaiting();
	
	UFUNCTION(BlueprintCallable, Category = "Metropia|Map")
	void SetText_TextBlock_Map(const FText& Text);
	
	UFUNCTION(BlueprintCallable, Category = "Metropia|Map")
	void SetImage_Image_MapIcon(UTexture2D* Texture2D);
	
	UPROPERTY(BlueprintReadWrite,meta=(BindWidgetOptional))
	TObjectPtr<UInv_HUDWidget> WBP_InventoryHUDWidget;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaCharacterHealthBar> WBP_PlayerHealthBar;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaBulletBar> WBP_BulletBar;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidget))
	TObjectPtr<UMetropiaInventorySpatialWidget> WBP_InventorySpatial;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidget))
	TObjectPtr<UInv_LootWindow> WBP_InventoryLoot;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UOverlay> Overlay_ProcessWaiting;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar_ProcessWaiting;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_ProcessContent;
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidget))
	TObjectPtr<UImage> Image_WeaponIcon;
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_HealItemCount;

private:
	void RaiseProcessWaitingZOrder();
	void InitializePlayerHealthBar();
	void InitializeBulletBar(UInv_InventoryComponent* PlayerInventoryComponent);
	void InitializeWeaponIcon(UInv_InventoryComponent* PlayerInventoryComponent);
	void UnbindWeaponIconDelegates();
	void RefreshWeaponIcon();

	UFUNCTION()
	void HandleInventoryEquipmentChanged(UInv_InventoryItem* Item);

	TWeakObjectPtr<UInv_InventoryComponent> WeaponIconInventoryComponent;
	FSlateBrush DefaultWeaponIconBrush;
};
