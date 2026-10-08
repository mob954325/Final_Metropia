/**
* @class : 레시피제작 가마솥 위젯입니다.
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaKettleWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;

UCLASS()
class METROPIA_API UMetropiaKettleWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	// 가마솥 세부 정보 위젯입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UUserWidget> WBP_KettleDetail;

	// 가마솥 상태를 초기화하는 버튼입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UButton> ResetButton;

	// 가마솥 이미지를 표시하는 위젯입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> KettleImage;

	// 요리 버튼에 표시되는 텍스트입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> CookButtonText;

	// 요리 실행 버튼입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UButton> CookButton;
};
