/*
* [261021] HUD 공통 객체로 호버 입력·사운드를 전달하고 동기화 연출 함수 제공
* @date 2026-10-21
*/

/*
* [261021] 서빙 결과별 퇴장 애니메이션(Exit_Success·Exit_Fail) 바인딩 및 선택 재생 추가
* @date 2026-10-21
*/

/*
* [261020] 고정 슬롯의 주문 설정·퇴장 후 Hidden 전환 및 카드 클릭 전달 추가
* @date 2026-10-20
*/

/*
* [261020] 주문 목록의 TextBlock_CustomerNumber를 BindWidget으로 연결
* @date 2026-10-20
*/

/*
* [261016] TextBlock_FoodName을 주문 모델의 요리 이름과 연결
* @date 2026-10-16
*/

/*
* [261016] 서빙 버튼 바인딩·상태·사운드를 독립 ServeButtonWidget으로 이동
* @date 2026-10-16
*/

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
class UTextBlock;
class UOverlay;
class URetainerBox;
class UWidgetAnimation;
class UOrderEntryObject;
class UOrderInteractionController;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnOrderPresentationFinished, bool /* bExitAnimation */);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnFixedOrderClicked, UOrderEntryObject*);

UCLASS()
class METROPIA_API UMetropiaOrderEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	void UpdateStressValue(float StressValue);
	void SetFixedOrder(UOrderEntryObject* Order);
	FOnFixedOrderClicked OnFixedOrderClicked;

	/* @Briefs 부모 위젯에서 전달하거나 엔트리 자체에서 감지한 호버 상태를 적용한다. */
	void SetHovered(bool bHovered);
	void ApplyOrderHovered(bool bHovered);

	float PlayEnterAnimation();
	void SetAnimateOnItemSet(bool bEnabled) { bAnimateOnItemSet = bEnabled; }
	FOnOrderPresentationFinished OnPresentationFinished;

	/* @Briefs 점으로 사라지는 퇴장 애니메이션을 재생하고 길이(초)를 돌려준다. 애니메이션이 없으면 0. */
	// 서빙 성공이면 Exit_Success, 실패면 Exit_Fail을 우선 재생하고 없으면 Animation_Exit을 쓴다.
	float PlayExitAnimation(bool bServeSucceeded);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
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

	// 서빙 성공 시 녹색으로 물들며 위로 올라가 사라진다.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Exit_Success;

	// 서빙 실패 시 빨간색으로 물들며 아래로 떨어져 사라진다.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Exit_Fail;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_FoodIcon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_FoodName;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_CustomerNumber;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaGuageBar> GuageBar_Stress;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonListView> CommonListView_Ingredients;

private:
	void RegisterInteraction();
	void UnregisterInteraction();
	TWeakObjectPtr<UOrderInteractionController> InteractionController;

	void ResetHoverState();
	void StopPresentationAnimations();

	UPROPERTY(Transient)
	TObjectPtr<UWidgetAnimation> ActivePresentationAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UOrderEntryObject> FixedOrder;

	bool bHideAfterExit = false;

	bool bIsExiting = false;
	bool bIsOrderHovered = false;
	bool bAnimateOnItemSet = true;
};
