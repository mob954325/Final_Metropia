/*
* [260921] 시스템 메뉴와 대화 위젯 제어 책임을 시스템 위젯 컨트롤러로 이동
* [260922] UMetropiaOptionWidget 작동 로직을 UMetropiaOptionWidgetController로 분리
* @date 2026-09-21
* @date 2026-09-22
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MetropiaSystemWidgetController.generated.h"

/**
 * @class : 위젯 입력을 처리하는 액터 컴포넌트
 * @detail : 입력 태그를 받아 시스템 메뉴 표시 태그와 일치하면 소유 컨트롤러의 BaseWidget에 메뉴 생성을 요청한다.
 * @author : 강성근
 */

class APlayerController;
class UBaseWidget;
class UCommonActivatableWidget;
class UMetropiaCombatSystemWidgetController;
class UMetropiaConversationWidget;

UENUM(BlueprintType)
enum class EMetropiaInputMode : uint8 { UIOnly, GameAndUI, GameOnly};

UCLASS()
class METROPIA_API UMetropiaSystemWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaSystemWidgetController();

	bool InputTagPressed(FGameplayTag InputTag);

	UFUNCTION(BlueprintCallable)
	void CreateSystemMenu();

	UFUNCTION(BlueprintCallable)
	void PlayConversation(FName SceneId);

	// 인풋모드 관리 함수
	UFUNCTION(BlueprintCallable)
	void SetInputMode(EMetropiaInputMode InputMode);

protected:
	// ESC 누르면 나오는 메뉴 위젯 바인딩해야함
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UCommonActivatableWidget> SystemMenuWidget;

	// 대화 위젯 바인딩해야함. UMetropiaConversationWidget을 상속한 BP 위젯을 지정한다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Widget")
	TSubclassOf<UMetropiaConversationWidget> ConversationWidget;

	UPROPERTY(EditDefaultsOnly, Category="SystemMenu|Input", meta=(Categories="InputTag"))
	FGameplayTag ShowSystemMenuInputTag;

private:
	bool IsShowSystemMenuInput(FGameplayTag InputTag) const;
	APlayerController* GetOwningPlayerController() const;
	UBaseWidget* GetBaseWidget() const;
	UMetropiaCombatSystemWidgetController* GetCombatSystemWidgetController() const;

	UFUNCTION()
	void HandleConversationFinished();

	TWeakObjectPtr<UMetropiaConversationWidget> ActiveConversationWidget;
};
