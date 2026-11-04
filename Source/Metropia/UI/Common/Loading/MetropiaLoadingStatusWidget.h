/*
* [261103] 로딩 화면 우측 하단 스프라이트, 상태 문구, Throbber/계속 아이콘 모듈 추가
* @date 2026-11-03
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaLoadingStatusWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;
class UWidgetAnimation;

/**
 * @details WBP_LoadingStatus의 뷰. 로딩 중에는 Throbber, 완료 후에는 계속 아이콘과 반복 애니메이션을 표시한다.
 */
UCLASS()
class METROPIA_API UMetropiaLoadingStatusWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category="Metropia|Loading", meta=(BindWidget))
	TObjectPtr<UImage> SpriteImage;

	UPROPERTY(BlueprintReadOnly, Category="Metropia|Loading", meta=(BindWidget))
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(BlueprintReadOnly, Category="Metropia|Loading", meta=(BindWidget))
	TObjectPtr<UWidget> LoadingThrobber;

	// 점멸하는 화살표 이미지 2개를 담는 패널.
	UPROPERTY(BlueprintReadOnly, Category="Metropia|Loading", meta=(BindWidget))
	TObjectPtr<UWidget> ContinueIcon;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Metropia|Loading", meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Anim_SpriteSway;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Metropia|Loading", meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Anim_ContinueBlink;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|Loading")
	TObjectPtr<UTexture2D> LoadingSprite;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|Loading")
	TObjectPtr<UTexture2D> CompletedSprite;

	// 로딩 스레드에서 그려지므로 애니메이션은 재생하지 않는다.
	void ShowLoading(const FText& InStatusText);

	// 게임 스레드에서만 호출한다. 반복 애니메이션을 재생한다.
	void ShowCompleted(const FText& InStatusText);
};
