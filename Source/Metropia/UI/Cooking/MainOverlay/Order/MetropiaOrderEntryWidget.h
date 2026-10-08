/*
* [261006] 주문 엔트리의 호버·누름 SFX 재생 및 부모 입력 전달 함수 추가
* [261006] 주문 버튼·서빙 문구 바인딩 및 BP 설정 색상으로 비활성·활성·호버 표시
* @date 2026-10-06
*/

/*
* [261001] 표시·숨김 애니메이션의 명시적 재생과 완료 알림 추가
* [261001] 부모 위젯과 엔트리가 공통으로 사용하는 SetHovered 함수 추가
* [261001] 외곽선 리테이너 바인딩과 호버 확대·축소 및 재사용 상태 초기화 추가
* @date 2026-10-01
* [260923] 주문 목록 재생성 없이 스트레스 게이지만 갱신하는 함수 추가
* @date 2026-09-23
* [260928] 입장(Animation_Enter)·퇴장(Animation_Exit) 애니메이션 바인딩 및 퇴장 재생 함수 추가
* @date 2026-09-28
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaOrderEntryWidget.generated.h"

/**
 * @details 주문목록 엔트리위젯
 * @authors 강성근
 */

class UCommonListView;
class UMetropiaGuageBar;
class UImage;
class UOverlay;
class URetainerBox;
class UWidgetAnimation;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnOrderPresentationFinished, bool /* bExitAnimation */);

UCLASS()
class METROPIA_API UMetropiaOrderEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	void UpdateStressValue(float StressValue);

	/* @Briefs 부모 위젯에서 전달하거나 엔트리 자체에서 감지한 호버 상태를 적용한다. */
	void SetHovered(bool bHovered);

	/* @Briefs 부모가 입력을 받는 주문 위젯에서도 엔트리의 누름 사운드를 재생한다. */
	void PlayPressedSound();

	UFUNCTION(BlueprintCallable, Category="Cooking|Order|Button")
	void SetOrderButtonEnabled(bool bEnabled);

	float PlayEnterAnimation();
	void SetAnimateOnItemSet(bool bEnabled) { bAnimateOnItemSet = bEnabled; }
	FOnOrderPresentationFinished OnPresentationFinished;

	/* @Briefs 점으로 사라지는 퇴장 애니메이션을 재생하고 길이(초)를 돌려준다. 애니메이션이 없으면 0. */
	float PlayExitAnimation();

protected:
	// HUD 등 기존 BP에서도 재사용할 수 있도록 새 바인딩은 선택 사항으로 둔다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> Image_OrderButton;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Server;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Order|Button")
	FLinearColor OrderButtonDisabledColor = FLinearColor(0.35f, 0.35f, 0.35f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Order|Button")
	FLinearColor OrderButtonActiveColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Order|Button")
	FLinearColor OrderButtonHoveredColor = FLinearColor(1.0f, 0.85f, 0.45f, 1.0f);
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnEntryReleased() override;
	virtual void OnAnimationFinished_Implementation(const UWidgetAnimation* Animation) override;

	// 입장·퇴장과 별개로 주문 카드 내부를 살짝 확대한다.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animation_Hover;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<URetainerBox> RetainerBox_Outline;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UOverlay> Overlay_33;

	// 목록에 추가될 때 아래에서 위로 들어온다.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animation_Enter;

	// 목록에서 빠지기 전 점으로 줄어들며 사라진다.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animation_Exit;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_FoodIcon;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaGuageBar> GuageBar_Stress;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonListView> CommonListView_Ingredients;

private:
	void UpdateOrderButtonColor();
	void ResetHoverState();
	void StopPresentationAnimations();

	UPROPERTY(Transient)
	TObjectPtr<UWidgetAnimation> ActivePresentationAnimation;

	bool bIsExiting = false;
	bool bIsOrderHovered = false;
	bool bOrderButtonEnabled = true;
	bool bAnimateOnItemSet = true;
};
