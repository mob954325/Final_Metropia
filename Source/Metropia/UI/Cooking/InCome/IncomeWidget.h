/*
* [260922] WBP_IncomeWidget C++ 부모 클래스 신규 작성: Is Variable 컴포넌트 BindWidget 노출
* [260922] SetMoneyText 추가: Controller가 값을 넣어주면 표시만 하는 View 전용 함수
*/

/**
 * @class 요리 매출(수익)을 표시하는 위젯입니다.
 * @date 2026-09-22
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "IncomeWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UHorizontalBox;
class UImage;
class UOverlay;
class UTextBlock;
class UVerticalBox;

UCLASS()
class METROPIA_API UIncomeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 매출 텍스트를 표시한다. 값 조회·가공은 Controller가 담당하고, 이 위젯은 표시만 한다.
	void SetMoneyText(const FText& InText);

protected:
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Value;
};
