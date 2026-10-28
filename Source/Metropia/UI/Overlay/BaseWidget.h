/*
* [261023] 지정 스택에 공통 시스템 대화상자를 표시하는 기능 추가
* @date 2026-10-23
* [260729] PlayConversation이 사용할 ConversationWidget 클래스 프로퍼티 추가
* [260729] HandleConversationFinished와 ActiveConversationWidget 추가. 대사 종료 시 위젯을 내린다
* [260921] 시스템 메뉴와 대화 제어 책임을 UMetropiaSystemWidgetController로 이동하고 UMG 스택 접근자만 유지
* @date 2026-07-29
* @date 2026-09-21
*/

/**
 * @class 인게임 HUD를 표현하는 기본 클래스입니다.
 * @brief 이 클래스를 상속받아서 각 게임모드의 HUD를 만들면 됩니다
 * 현재 사용중인 위젯은
 *	BattleBaseWidget	: 전투 HUD
 *	ManageBaseWidget	: 경영 HUD
 * @detail : SystemMenuWidget 클래스를 지정해 CreateSystemMenu로 ESC 메뉴를 생성하고, 전투 조준 컴포넌트 토글과 UI 전용 입력 모드를 관리한다.
 * @detail [260921] 시스템 메뉴·대화의 생성과 입력 제어는 UMetropiaSystemWidgetController가 맡고, 이 클래스는 바인딩된 UMG 스택만 제공한다.
 * @author : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "BaseWidget.generated.h"

class UCommonActivatableWidgetStack;
class UMetropiaSystemDialogWidget;

UCLASS()
class METROPIA_API UBaseWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UBaseWidget(const FObjectInitializer& ObjectInitializer);
	UMetropiaSystemDialogWidget* ShowSystemDialog(UCommonActivatableWidgetStack* InStack,
		const FText& InMessage, FSimpleDelegate InConfirmed, FSimpleDelegate InCancelled = FSimpleDelegate());

	UCommonActivatableWidgetStack* GetMenuWidgetStack() const;
	UCommonActivatableWidgetStack* GetGameHUDWidgetStack() const;
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Widget")
	TSoftClassPtr<UMetropiaSystemDialogWidget> SystemDialogClass;

	// 시스템 창 스택, 20
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> WidgetStack_MenuStack;
	
	// 다이얼로그, 튜토리얼, 인벤토리 창 스택, 10
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> WidgetStack_GameHUDStack;
};
