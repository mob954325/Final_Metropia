/*
* [261020] 화면 위젯 구성 후 팝업 재생으로 최초 표시 시 재생 누락 방지
* @date 2026-10-20
*/

/*
* [261020] 감정 아이콘 팝업 애니메이션 재생 함수와 선택 바인딩 추가
* @date 2026-10-20
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WorldIconWidget.generated.h"

class UImage;
class UWidgetAnimation;
/**
 * @brief 이미지 설정가능한 위젯
 * @author 이성호
 */
UCLASS()
class METROPIA_API UWorldIconWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Character Icon")
	void SetIcon(UTexture2D* InTexture);

	// 이모트 표시 요청마다 팝업을 처음부터 재생한다.
	void PlayPopupAnimation();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage;

	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Popup;
};
