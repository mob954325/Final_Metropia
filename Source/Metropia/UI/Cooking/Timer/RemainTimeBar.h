/*
* [261001] TextBlock_Time 외 컴포넌트 바인딩과 게이지 함수 선언 주석 처리
* @date 2026-10-01
*/

/*
* [260922] WBP_RemainTimeBar C++ 부모 클래스 신규 작성: Is Variable 컴포넌트 BindWidget 노출
* [260922] 타이머 텍스트 입력을 const 참조로 변경
* [260922] 남은 시간 비율을 게이지바에 반영하는 함수 추가
* @date 2026-09-22
*/

/**
 * @class 요리 제한 시간(남은 시간)을 표시하는 위젯입니다.
 * @date 2026-09-22
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RemainTimeBar.generated.h"

// class UCanvasPanel;
// class UMetropiaGuageBar;
class UTextBlock;

UCLASS()
class METROPIA_API URemainTimeBar : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetTimerText(const FText& Text);
	// void SetTimerProgress(float Progress);
	// UMetropiaGuageBar* GetGuageBar_Remain();

protected:
	// UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	// TObjectPtr<UCanvasPanel> CanvasPanel_Root;

	// UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	// TObjectPtr<UTextBlock> TextBlock_Label;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_Time;

	// UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	// TObjectPtr<UMetropiaGuageBar> GuageBar_Remain;
};
