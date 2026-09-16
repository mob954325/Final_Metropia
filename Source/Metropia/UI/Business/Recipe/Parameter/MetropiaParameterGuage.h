/**
 * @class : 경영 레시피개발 위젯입니다.
 * @brief : 결과창 위젯중 일부분인 파라미터 게이지 위젯입니다.
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaParameterGuage.generated.h"

class UTextBlock;
class UMetropiaGuageBar;

UCLASS()
class METROPIA_API UMetropiaParameterGuage : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaGuageBar> ParameterGuageBar;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ParameterNameText;
	
public:
	UFUNCTION(BlueprintCallable)
	void SetParameterText(FText& Text);
	
	UFUNCTION(BlueprintCallable)
	float SetParamterPercent(float Value);
	
	UFUNCTION(BlueprintCallable)
	float GetParamterPercent();
};
