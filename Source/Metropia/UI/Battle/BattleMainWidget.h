/*
* [261002] 수류탄(BP_Grenade) 갯수를 TextBlock_SpecialAttackCount에 연동
* @date 2026-10-02
*/
/**
 * @class : 위젯 블루프린트로 만들어 관리하기 위한 UBattleMainWidget 클래스입니다
 * @authors : 이창진
 */

// UPDATE 260514 : 부모클래스 UBaseWidget으로 변경
// UPDATE 260601 : WBP_PlayerHealthBar를 BindWidgetOptional로 추가. HUD에서 보여 줄 체력바입니다.
// UPDATE 260720 : WBP_Crosshair 추가. 크로스헤어 위젯입니다.
// UPDATE 260729 : 주사기(체력 포션) 갯수를 TextBlock_HealItemCount에 연동.
// UPDATE 261002 : 수류탄(BP_Grenade) 갯수를 TextBlock_SpecialAttackCount에 연동. 주사기와 같은 인벤토리 델리게이트를 공유.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "../Overlay/BaseWidget.h"
#include "Styling/SlateBrush.h"
#include "Weapon/MetropiaWeaponHUDFeedbackSettings.h"
#include "BattleMainWidget.generated.h"

class UMetropiaCappedHealthBar;
class UMetropiaCrosshairWidget;
class UCanvasPanel;
class UImage;
class UMetropiaInventorySpatialWidget;
class UInv_HUDWidget;
class UInv_InventoryComponent;
class UInv_InventoryItem;
class UInv_LootWindow;
class UMetropiaBulletBar;
class UMetropiaCharacterHealthBar;
class UMetropiaCharacterStaminaBar;
class UMetropiaLootNotificationListWidget;
class UOverlay;
class UProgressBar;
class UMetropiaWeaponHUDFeedbackWidget;

UCLASS()
class METROPIA_API UBattleMainWidget : public UBaseWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	UMetropiaLootNotificationListWidget* GetLootNotificationListWidget() const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon HUD Feedback", meta=(ToolTip="무기 HUD 연출 설정. 색상, 숫자 배율, 반동, 점멸 시간과 횟수를 조정합니다."))
	FMetropiaWeaponHUDFeedbackSettings WeaponHUDFeedbackSettings;

	// Use this node to apply changes during play; Class Defaults apply automatically.
	UFUNCTION(BlueprintCallable, Category="Weapon HUD Feedback")
	void SetWeaponHUDFeedbackSettings(const FMetropiaWeaponHUDFeedbackSettings& InSettings);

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

	// ProcessLabel: 이 진행바가 무슨 작업인지("제작", "장전", "회복" 등). "{Label} 준비 중...", "{Label} 중... N초", "{Label} 완료"로 표시된다.
	UFUNCTION(BlueprintCallable, Category = "Metropia|Process")
	void ShowProcessWaiting(const FText& ProcessLabel);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Process")
	void UpdateProcessWaiting(float Percent, int32 RemainingSeconds);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Process")
	void HideProcessWaiting();

	static FText FormatProcessShowText(const FText& ProcessLabel);
	static FText FormatProcessUpdateText(const FText& ProcessLabel, int32 RemainingSeconds);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Map")
	void SetText_TextBlock_Map(const FText& Text);
	
	UFUNCTION(BlueprintCallable, Category = "Metropia|Map")
	void SetImage_Image_MapIcon(UTexture2D* Texture2D);
	
	UPROPERTY(BlueprintReadWrite,meta=(BindWidgetOptional))
	TObjectPtr<UInv_HUDWidget> WBP_InventoryHUDWidget;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaCappedHealthBar> WBP_PlayerHealthBar;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaCharacterStaminaBar> WBP_PlayerStaminaBar;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaBulletBar> WBP_BulletBar;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidget))
	TObjectPtr<UMetropiaInventorySpatialWidget> WBP_InventorySpatial;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidget))
	TObjectPtr<UInv_LootWindow> WBP_InventoryLoot;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UCanvasPanel> Process_CanvasPanel;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar_ProcessWaiting;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_ProcessContent;
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidget))
	TObjectPtr<UImage> Image_WeaponIcon;
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_HealItemCount;
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_SpecialAttackCount;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaCrosshairWidget> WBP_Crosshair;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaLootNotificationListWidget> WBP_LootNotificationList;

private:
	void InitializeLootNotificationList();
	void RaiseProcessWaitingZOrder();
	void InitializePlayerHealthBar();
	void InitializePlayerStaminaBar();
	void InitializeBulletBar(UInv_InventoryComponent* PlayerInventoryComponent);
	void InitializeWeaponIcon(UInv_InventoryComponent* PlayerInventoryComponent);
	void UnbindWeaponIconDelegates();
	void RefreshWeaponIcon();
	void InitializeWeaponFeedback();
	void RefreshWeaponFeedback();
	UFUNCTION()
	void HandleWeaponAmmoChanged(UInv_InventoryItem* Item);
	UFUNCTION()
	void HandleWeaponFired(UInv_InventoryItem* Item);

	void InitializeSyringeCount(UInv_InventoryComponent* PlayerInventoryComponent);
	void UnbindSyringeCountDelegates();
	void RefreshSyringeCount();
	void RefreshSpecialAttackCount();

	UFUNCTION()
	void HandleInventoryEquipmentChanged(UInv_InventoryItem* Item);

	UFUNCTION()
	void HandleSyringeInventoryChanged(UInv_InventoryItem* Item);

	TWeakObjectPtr<UInv_InventoryComponent> WeaponIconInventoryComponent;
	TWeakObjectPtr<UInv_InventoryComponent> SyringeInventoryComponent;
	FSlateBrush DefaultWeaponIconBrush;
	bool bCapturedDefaultWeaponIcon = false;
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaWeaponHUDFeedbackWidget> WeaponFeedbackWidget;
	FText CachedProcessLabel;

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaLootNotificationListWidget> LootNotificationListWidget;
};
