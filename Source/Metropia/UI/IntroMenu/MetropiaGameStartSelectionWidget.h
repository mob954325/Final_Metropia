/*
* [260930] WBP_GameStartSelection EventGraph(전투/영업 시작 버튼 → 레벨 이동)를 C++로 이전
* @date 2026-09-30
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaGameStartSelectionWidget.generated.h"

class UMetropiaButton;

/**
 * @details 게임 시작 지점 선택 팝업. 전투 시작은 BattleLevel, 영업 시작은 BusinessLevel로 이동한다.
 * @authors 강성근
 */
UCLASS()
class METROPIA_API UMetropiaGameStartSelectionWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	// 전투 시작 버튼
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaButton> BattleStart;

	// 영업 시작 버튼
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaButton> BusinessStart;

	// 전투 시작 시 이동할 레벨 (DungeonTest)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Level")
	TSoftObjectPtr<UWorld> BattleLevel;

	// 영업 시작 시 이동할 레벨 (CookingLevel)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Level")
	TSoftObjectPtr<UWorld> BusinessLevel;

private:
	void ResetGameProgress();

	UFUNCTION()
	void HandleBattleStartClicked();

	UFUNCTION()
	void HandleBusinessStartClicked();
};
