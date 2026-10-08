/**
 * @class 레시피 위젯 - 결과 미리보기 위젯의 화제성 파라미터입니다.
 * @brief 위젯 내부 컴포넌트를 C++에서 수정할수 있게하기위해 만든 클래스입니다.
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaInfluenceGuage.generated.h"

class UMetropiaGuageBar;

UCLASS()
class METROPIA_API UMetropiaInfluenceGuage : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaGuageBar> GuageBar;
};
