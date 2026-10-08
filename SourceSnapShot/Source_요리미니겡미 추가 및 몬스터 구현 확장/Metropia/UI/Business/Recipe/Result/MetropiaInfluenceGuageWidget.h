/**
 * @class 화제성 게이지를 다루는 클래스입니다
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaInfluenceGuageWidget.generated.h"

class UMetropiaGuageBar;

UCLASS()
class METROPIA_API UMetropiaInfluenceGuageWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaGuageBar> GuageBar;
	
	UFUNCTION(BlueprintCallable)
	void SetInfluenceValue(float Value);
};
