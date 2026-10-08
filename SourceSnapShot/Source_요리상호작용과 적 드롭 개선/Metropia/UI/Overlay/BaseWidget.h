/*
* [260729] PlayConversation이 사용할 ConversationWidget 클래스 프로퍼티 추가
* [260729] HandleConversationFinished와 ActiveConversationWidget 추가. 대사 종료 시 위젯을 내린다
* @date 2026-07-29
*/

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
class UMetropiaConversationWidget;

UCLASS()
class METROPIA_API UBaseWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	// ESC 누르면 나오는 메뉴 위젯 바인딩해야함
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UCommonActivatableWidget> SystemMenuWidget;

	// 대화 위젯 바인딩해야함. UMetropiaConversationWidget을 상속한 BP 위젯을 지정한다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UMetropiaConversationWidget> ConversationWidget;

	// ESC 누르면 나오는 메뉴 생성함수
	UFUNCTION(BlueprintCallable)
	virtual void CreateSystemMenu();
	
	// 대화스크립트 재생함수
	UFUNCTION(BlueprintCallable)
	virtual void PlayConversation(FName SceneId);
	
protected:
	// 시스템 창 스택, 20
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonActivatableWidgetStack> WidgetStack_MenuStack; 
	
	// 외부 팝업 창, 30
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonActivatableWidgetStack> WidgetStack_ModalStack;
	
	// 다이얼로그, 튜토리얼, 인벤토리 창 스택, 10
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonActivatableWidgetStack> WidgetStack_GameHUDStack; 

	UFUNCTION(BlueprintCallable)
	void SetCombatChaseComponent(bool bActive);
	
private:
	void SetInputModeUIOnly();

	// OnConversationFinished에 연결된다. 대사가 끝난 대화 위젯을 스택에서 내린다
	UFUNCTION()
	void HandleConversationFinished();

	// PlayConversation이 재생시킨 대화 위젯. 델리게이트에 페이로드가 없어 대상을 여기서 기억한다
	TWeakObjectPtr<UMetropiaConversationWidget> ActiveConversationWidget;
};
