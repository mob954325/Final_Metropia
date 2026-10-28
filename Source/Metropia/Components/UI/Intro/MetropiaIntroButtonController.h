/*
* [261023] 타이틀 종료 버튼의 확인 대화상자 참조 추가
* @date 2026-10-23
* [260922] 시퀀스 종료·크레딧·게임 종료 핸들러 구현
* [260922] 타이틀 설정 버튼이 옵션 위젯을 메뉴 스택에 표시하도록 추가
* [260922] 옵션 위젯 표시 책임을 UMetropiaOptionWidgetController로 위임
* [260921] 타이틀 버튼 입력과 시퀀스 재생을 담당하는 인트로 전용 컨트롤러 추가
* @date 2026-09-22
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaIntroButtonController.generated.h"

class UMetropiaDescriptorBaseWidget;
class ALevelSequenceActor;
class AMetropiaIntroPlayerController;
class UButton;
class UCommonActivatableWidget;
class ULevelSequencePlayer;
class UMetropiaTitleButtonsWidget;
class UMetropiaSystemDialogWidget;

/**
 * @class : 타이틀 메뉴 버튼 상호작용을 처리하는 인트로 전용 컨트롤러
 * @detail : View의 버튼 이벤트를 바인딩하고, 소유 IntroPlayerController가 생성한 시퀀스 런타임 객체를 약하게 참조한다.
 * @author : 강성근
 */
UCLASS(ClassGroup=(UI), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaIntroButtonController : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaIntroButtonController();

	void Initialize(
		UMetropiaTitleButtonsWidget* InTitleButtonsWidget,
		UButton* InStartButton,
		UButton* InSettingButton,
		UButton* InCreditButton,
		UButton* InExitButton);

protected:
	UPROPERTY(EditDefaultsOnly, Category="ActivatableWidgets")
	TSubclassOf<UMetropiaDescriptorBaseWidget> DescriptorWidget;

	/** @brief 크레딧 버튼에서 메뉴 스택에 표시할 위젯 */
	UPROPERTY(EditDefaultsOnly, Category="ActivatableWidgets")
	TSubclassOf<UCommonActivatableWidget> CreditWidget;
	
private:
	AMetropiaIntroPlayerController* GetIntroPlayerController() const;
	void BindButtons();
	void UnbindButtons();

	UFUNCTION()
	void HandleButtonHovered();

	UFUNCTION()
	void HandleButtonClicked();

	UFUNCTION()
	void HandleSequencePlayerFinished();

	UFUNCTION()
	void HandleStartButtonClicked();

	UFUNCTION()
	void HandleSettingButtonClicked();

	UFUNCTION()
	void HandleCreditButtonClicked();

	UFUNCTION()
	void HandleExitButtonClicked();

	TWeakObjectPtr<UMetropiaTitleButtonsWidget> TitleButtonsWidget;
	TWeakObjectPtr<UMetropiaSystemDialogWidget> ExitDialog;
	TWeakObjectPtr<UButton> StartButton;
	TWeakObjectPtr<UButton> SettingButton;
	TWeakObjectPtr<UButton> CreditButton;
	TWeakObjectPtr<UButton> ExitButton;
	
	TWeakObjectPtr<ULevelSequencePlayer> SequencePlayer;
	TWeakObjectPtr<ALevelSequenceActor> SequenceActor;
};
