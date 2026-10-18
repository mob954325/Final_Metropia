/*
* [261013] 도마 연타 안내와 상호작용 색상 점등 효과 추가
* @date 2026-10-13
*/
#pragma once

#include "CoreMinimal.h"
#include "Metropia/UI/Common/Text/MetropiaWorldTextWidget.h"
#include "CuttingBoardGuideWidget.generated.h"

/**
 * @brief 도마 손질 중 연타 안내를 표시하고 입력마다 잠깐 점등한다.
 */
UCLASS()
class METROPIA_API UCuttingBoardGuideWidget : public UMetropiaWorldTextWidget
{
	GENERATED_BODY()

public:
	UCuttingBoardGuideWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category="Cooking|Guide")
	void PlayInteractionFlash();

	UFUNCTION(BlueprintCallable, Category="Cooking|Guide")
	void ResetInteractionFlash();

	virtual void SynchronizeProperties() override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Guide|Flash")
	FLinearColor NormalBackgroundColor = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Guide|Flash")
	FLinearColor NormalTextColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Guide|Flash")
	FLinearColor FlashBackgroundColor = FLinearColor(1.f, 0.8f, 0.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Guide|Flash")
	FLinearColor FlashTextColor = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Guide|Flash", meta=(ClampMin="0.01", Units="s"))
	float FlashDuration = 0.18f;

private:
	// 템플릿의 디자이너 이름과 무관하게 부모의 배경·텍스트 참조를 연결한다.
	void ResolveGuideWidgets();
	void ApplyFlashColor(float FlashAmount);

	float FlashElapsedSeconds = -1.f;
};
