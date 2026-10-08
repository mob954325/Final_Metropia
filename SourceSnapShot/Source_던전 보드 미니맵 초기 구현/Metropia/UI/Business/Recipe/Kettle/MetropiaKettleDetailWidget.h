/**
 * @class : 솥 위젯의 지상/지하 표현하는 위젯입니다
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaKettleDetailWidget.generated.h"

class UTextBlock;
class UMetropiaGuageBar;

UCLASS()
class METROPIA_API UMetropiaKettleDetailWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaGuageBar> WBP_GuageBar;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> OriginText;
};
