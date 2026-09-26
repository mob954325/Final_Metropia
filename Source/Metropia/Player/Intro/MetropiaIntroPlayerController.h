/*
* [260921] 인트로 시퀀스 모델과 타이틀 버튼 컨트롤러의 소유 책임을 PlayerController로 이동
* [260922] 옵션 위젯 컨트롤러 컴포넌트 등록
* @date 2026-09-21
* @date 2026-09-22
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MetropiaIntroPlayerController.generated.h"

class ALevelSequenceActor;
class ULevelSequence;
class ULevelSequencePlayer;
class UMetropiaIntroButtonController;
class UMetropiaOptionWidgetController;
class UMetropiaSystemWidgetController;

/**
 * @class : 인트로 화면의 모델과 UI 컨트롤러를 소유하는 PlayerController
 * @detail : 레벨 시퀀스 런타임 객체를 생성·보존하고 타이틀 버튼 컨트롤러를 제공한다.
 * @details 인트로 메뉴용 PC입니다.
 * @author : 강성근
 * @authors 강성근
 */
UCLASS()
class METROPIA_API AMetropiaIntroPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMetropiaIntroPlayerController();

	bool CreateNewPlaySequencePlayer();

	ULevelSequencePlayer* GetNewPlaySequencePlayer() const;
	ALevelSequenceActor* GetNewPlaySequenceActor() const;
	UMetropiaIntroButtonController* GetIntroButtonController() const;

protected:
	/** @brief 새 게임 시작 전 재생할 레벨 시퀀스 에셋 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Intro|Model")
	TObjectPtr<ULevelSequence> NewPlaySequenceAsset;

	/** @brief 타이틀 버튼 입력을 담당하는 인트로 전용 컨트롤러 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Intro|Controller")
	TObjectPtr<UMetropiaIntroButtonController> IntroButtonController;

	/** @brief 옵션 위젯의 초기화·이벤트 처리를 담당하는 컨트롤러 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Widget")
	TObjectPtr<UMetropiaOptionWidgetController> OptionWidgetControllerComponent;
	
	/** @brief 다른 UI의 입력 모드 처리를 위해 유지하는 기존 컨트롤러 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Widget")
	TObjectPtr<UMetropiaSystemWidgetController> MetropiaSystemWidgetController;

	/** @brief PlayerController가 수명 동안 강하게 보존하는 시퀀스 런타임 모델 */
	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> SequencePlayer;

	/** @brief SequencePlayer 생성 시 함께 생성되는 런타임 액터 */
	UPROPERTY(Transient)
	TObjectPtr<ALevelSequenceActor> SequenceActor;
};
