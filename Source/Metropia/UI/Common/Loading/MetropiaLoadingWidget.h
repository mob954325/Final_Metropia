/*
* [261103] 로딩 전 구성 설정, 로딩 완료 후 게임 스레드 전환, 클릭 시 로딩 화면 종료를 담당하는 위젯 추가
* @date 2026-11-03
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaLoadingWidget.generated.h"

class UMetropiaLoadingStatusWidget;
class UTextBlock;

/**
 * @details WBP_LoadingWidget의 뷰. MoviePlayer 로딩 스레드에서 그려지는 동안에는 구성을 바꾸지 않고,
 *          맵 로드 완료 후 게임 스레드 틱에서 완료 구성으로 전환한 뒤 클릭을 받아 로딩 화면을 끝낸다.
 */
UCLASS()
class METROPIA_API UMetropiaLoadingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category="Metropia|Loading", meta=(BindWidget))
	TObjectPtr<UTextBlock> TipText;

	UPROPERTY(BlueprintReadOnly, Category="Metropia|Loading", meta=(BindWidget))
	TObjectPtr<UMetropiaLoadingStatusWidget> WBP_LoadingStatus;

	// 로딩 화면을 띄우기 전 게임 스레드에서 호출한다.
	void SetupLoading(const FText& InTipText, const FText& InStatusText, const FText& InCompletedStatusText, float InMinLoadingStateDuration);

	// 맵 로드 완료 시 게임 스레드에서 호출한다. 실제 전환은 다음 게임 스레드 틱에서 한다.
	void NotifyLoadingFinished();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	FText CompletedStatusText;
	float MinLoadingStateDuration = 0.f;
	double LoadingStartTime = 0.0;
	bool bLoadingFinished = false;
	bool bShowingCompleted = false;
};
