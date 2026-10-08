/**
 * @class 인게임 HUD를 표현하는 기본 클래스입니다.
 * @brief 이 클래스를 상속받아서 각 게임모드의 HUD를 만들면 됩니다
 * 현재 사용중인 위젯은
 *	BattleBaseWidget	: 전투 HUD
 *	ManageBaseWidget	: 경영 HUD
 * @detail : SystemMenuWidget 클래스를 지정해 CreateSystemMenu로 ESC 메뉴를 생성하고, 전투 조준 컴포넌트 토글과 UI 전용 입력 모드를 관리한다.
 * @author : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "../SystemMenu/MetropiaSystemMenuWidget.h"
#include "BaseWidget.generated.h"

class UCommonActivatableWidgetStack;

UCLASS()
class METROPIA_API UBaseWidget : public UCommonUserWidget
{
	GENERATED_BODY()
	
	
public:
	// ESC 누르면 나오는 메뉴 위젯 바인딩해야함
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UCommonActivatableWidget> SystemMenuWidget;

	// ESC 누르면 나오는 메뉴 생성함수
	UFUNCTION(BlueprintCallable)
	virtual void CreateSystemMenu();
	
protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonActivatableWidgetStack> CommonActivatableWidgetStack;

	UFUNCTION(BlueprintCallable)
	void SetCombatChaseComponent(bool bActive);
	
private:
	void SetInputModeUIOnly();
};
