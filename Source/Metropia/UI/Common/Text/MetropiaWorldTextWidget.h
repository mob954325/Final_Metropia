#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaWorldTextWidget.generated.h"

class UBorder;
class UTextBlock;

/**
 * @brief 검정 배경 위에 변경 가능한 텍스트를 표시하는 월드 안내 위젯이다.
 */
UCLASS()
class METROPIA_API UMetropiaWorldTextWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintGetter, Category="UI|WorldText")
	FText GetText() const;

	UFUNCTION(BlueprintSetter, Category="UI|WorldText")
	void SetText(const FText& InText);

	virtual void SynchronizeProperties() override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(EditAnywhere, BlueprintGetter=GetText, BlueprintSetter=SetText, Category="UI|WorldText", meta=(MultiLine=true))
	FText Text;

	// 디자이너에서 같은 이름으로 구성하면 해당 위젯을 사용한다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UBorder> BackgroundBorder;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> LabelText;
};
