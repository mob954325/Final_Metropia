/*
* [261021] HUD 공통 객체로 호버·사운드·서빙을 연결하고 기존 BP 호버 애니메이션 바인딩
* @date 2026-10-21
*/

/*
* [261021] 주문 엔트리·독립 서빙 버튼 바인딩과 전용 모델·연출 상태 제거
* @date 2026-10-21
*/

/*
* [261020] 손님 번호 TextBlock_CustomerNumber의 BindWidget 및 갱신 함수 추가
* @date 2026-10-20
*/

/*
* [261020] 주문 표시 시 재생할 팝업 애니메이션(Anim_Popup) 선택 바인딩 추가
* @date 2026-10-20
*/

/*
* [261016] 주문 아이콘 누름·뗌 연출용 BP 이벤트(OnOrderPressed/OnOrderReleased) 추가
* @date 2026-10-16
*/

/*
* [261016] 직접 배치한 WBP_ServeButton의 클릭과 서빙 가능 상태를 고객 주문에 연결
* @date 2026-10-16
*/

/*
* [261016] 원형 주문 아이콘의 음식 이미지·인내심 게이지 바인딩 및 기존 엔트리 선택 바인딩
* @date 2026-10-16
*/

/*
* [261006] 음식 소지 여부에 따른 HitTest 차단과 주문 버튼 활성 상태 동기화
* @date 2026-10-06
*/

/*
* [261001] 주문 위젯 표시·숨김 애니메이션 완료 처리 및 전환 중 입력 차단
* [261001] 부모 위젯의 마우스 진입·이탈을 주문 엔트리의 호버 상태로 전달
* [261001] 아이콘 이미지 대신 주문 엔트리 위젯(음식·재료·스트레스 게이지)을 표시하도록 변경
* @date 2026-10-01
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CustomerOrderWidget.generated.h"

class AMeropiaCookingPlayerController;
class AMetropiaCookingCustomerCharacter;
class UImage;
class UWidgetAnimation;
class UTextBlock;
class UMetropiaThrottleBarWidget;
class UOrderInteractionController;
class URetainerBox;

DECLARE_MULTICAST_DELEGATE(FOnCustomerOrderHidden);

/**
 * @brief 주문 아이콘 클릭을 해당 손님의 음식 서빙 요청으로 연결한다.
 * @details 손님의 주문 내용은 하위 UMetropiaOrderEntryWidget(OrderEntryWidget)으로 표시한다.
 * @details [261021] 엔트리 연결을 제거하고 음식 아이콘·인내심 게이지·손님 번호를 직접 갱신한다.
 * @author 이성호, 강성근
 */
UCLASS()
class METROPIA_API UCustomerOrderWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Cooking|Customer|Order")
	void SetCustomer(AMetropiaCookingCustomerCharacter* InCustomer);

	UFUNCTION(BlueprintPure, Category="Cooking|Customer|Order")
	AMetropiaCookingCustomerCharacter* GetCustomer() const;

	/* @Briefs 손님의 현재 주문(음식·재료)으로 엔트리 위젯을 다시 채운다. 손님의 SetOrder 이후에 호출한다. */
	// [261021] 현재 주문의 음식 아이콘·인내심 게이지·손님 번호를 갱신한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Customer|Order")
	void RefreshOrder();

	UFUNCTION(BlueprintCallable, Category="Cooking|Customer|Order")
	bool TryServeOrder();

	void ShowOrder();
	void HideOrder();
	FOnCustomerOrderHidden OnOrderHidden;
	void ApplyOrderHovered(bool bHovered);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/* @Briefs 서빙 가능한 좌클릭을 눌렀을 때 호출된다. 눌림 연출용. */
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|Customer|Order")
	void OnOrderPressed();

	/* @Briefs OnOrderPressed 이후 같은 아이콘 위에서 좌클릭을 뗐을 때 서빙 직전에 호출된다. 눌림 복귀 연출용. */
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|Customer|Order")
	void OnOrderReleased();

	// 주문 목록(HUD)과 같은 엔트리 위젯을 손님 머리 위에서도 쓴다.
	// [261016] 원형 아이콘에서는 제거하며 기존 엔트리를 쓰는 BP만 선택적으로 연결한다.
	// [261021] 기존 엔트리 선택 바인딩도 제거했다.

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_CustomerNumber;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> Image_FoodIcon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaThrottleBarWidget> ThrottleBar_Patience;

	// 주문이 표시될 때(ShowOrder) 재생한다. BP에 같은 이름의 애니메이션이 없으면 건너뛴다.
	UPROPERTY(BlueprintReadOnly, Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Popup;

	UPROPERTY(BlueprintReadOnly, Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Hover;

	UPROPERTY(BlueprintReadOnly, Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Unhover;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<URetainerBox> RetainerBox_Outline;

private:
	void RegisterInteraction();
	void UnregisterInteraction();
	TWeakObjectPtr<UOrderInteractionController> InteractionController;
	bool bOrderHovered = false;

	AMeropiaCookingPlayerController* GetCookingPlayerController() const;
	bool HasHeldFood() const;
	void RefreshInteractionState();
	void RefreshCustomerNumber();

	bool bOrderShown = false;
	bool bOrderPressed = false;

	UPROPERTY(Transient)
	TWeakObjectPtr<AMetropiaCookingCustomerCharacter> Customer;

	// 엔트리 위젯에 넘긴 주문 모델. 재료 모델까지 GC되지 않게 여기서 붙들고 있는다.
	// [261021] 엔트리 연결과 함께 해당 모델 보관을 제거했다.
};
