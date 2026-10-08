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
class UMetropiaOrderEntryWidget;
class UOrderEntryObject;

DECLARE_MULTICAST_DELEGATE(FOnCustomerOrderHidden);

/**
 * @brief 주문 아이콘 클릭을 해당 손님의 음식 서빙 요청으로 연결한다.
 * @details 손님의 주문 내용은 하위 UMetropiaOrderEntryWidget(OrderEntryWidget)으로 표시한다.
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
	UFUNCTION(BlueprintCallable, Category="Cooking|Customer|Order")
	void RefreshOrder();

	UFUNCTION(BlueprintCallable, Category="Cooking|Customer|Order")
	bool TryServeOrder();

	void ShowOrder();
	void HideOrder();
	FOnCustomerOrderHidden OnOrderHidden;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// 주문 목록(HUD)과 같은 엔트리 위젯을 손님 머리 위에서도 쓴다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOrderEntryWidget> OrderEntryWidget;

private:
	AMeropiaCookingPlayerController* GetCookingPlayerController() const;
	bool HasHeldFood() const;
	void RefreshInteractionState();
	void HandlePresentationFinished(bool bExitAnimation);

	bool bOrderShown = false;
	bool bPresentationTransitioning = false;

	UPROPERTY(Transient)
	TWeakObjectPtr<AMetropiaCookingCustomerCharacter> Customer;

	// 엔트리 위젯에 넘긴 주문 모델. 재료 모델까지 GC되지 않게 여기서 붙들고 있는다.
	UPROPERTY(Transient)
	TObjectPtr<UOrderEntryObject> OrderEntry;
};
