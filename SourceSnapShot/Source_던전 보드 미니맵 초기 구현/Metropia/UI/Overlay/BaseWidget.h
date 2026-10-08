/**
 * @class 인게임 HUD를 표현하는 기본 클래스입니다.
 * @brief 이 클래스를 상속받아서 각 게임모드의 HUD를 만들면 됩니다
 * 현재 사용중인 위젯은
 *	BattleBaseWidget (진행중)	: 전투 HUD
 *	ManageBaseWidget (예정)		: 경영 HUD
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
	// TODO::시스템메뉴 위젯 만들기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI")
	TSubclassOf<UMetropiaSystemMenuWidget> SystemMenuWidget;
	
protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonActivatableWidgetStack> CommonActivatableWidgetStack;
	
	
	// ESC 누르면 나오는 메뉴 생성함수
	UFUNCTION(BlueprintAuthorityOnly)
	virtual void CreateSystemMenu(){}
};
