/**
 * @class : 위젯 블루프린트로 만들어 관리하기 위한 UBattleMainWidget 클래스입니다
 * @authors : 이창진
 */

// UPDATE 260514 : 부모클래스 UBaseWidget으로 변경

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "../Overlay/BaseWidget.h"
#include "BattleMainWidget.generated.h"

class UInv_HUDWidget;
class UInv_InventoryBase;
class UInv_LootWindow;

UCLASS()
class METROPIA_API UBattleMainWidget : public UBaseWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> IpAddress_Text;
	
	UPROPERTY(BlueprintReadWrite,meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> UserName_Text;

	UFUNCTION(BlueprintPure, Category="Metropia|Attributes")
	float GetLocalPlayerHealth() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Attributes")
	float GetLocalPlayerMaxHealth() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Attributes")
	float GetLocalPlayerHealthPercent() const;
	
	UPROPERTY(BlueprintReadWrite,meta=(BindWidgetOptional))
	TObjectPtr<UInv_HUDWidget> WBP_InventoryHUDWidget;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidget))
	TObjectPtr<UInv_InventoryBase> WBP_InventorySpatial;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidget))
	TObjectPtr<UInv_LootWindow> WBP_InventoryLoot;
};
