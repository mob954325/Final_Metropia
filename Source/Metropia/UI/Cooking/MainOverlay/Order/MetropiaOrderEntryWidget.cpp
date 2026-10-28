/*
* [261021] 손님 몸체와 주문 위젯의 호버 입력을 공통 원본으로 처리
* @date 2026-10-21
*/

/*
* [261021] 같은 손님의 카드·아이콘 호버와 입력 사운드를 HUD 공통 객체로 연결
* @date 2026-10-21
*/

/*
* [261021] 주문 모델의 서빙 결과로 Exit_Success·Exit_Fail 중 퇴장 애니메이션 선택
* @date 2026-10-21
*/

/*
* [261021] UI 카테고리 입력음을 PlayUISound로 재생하여 카테고리 불일치 차단 수정
* @date 2026-10-21
*/

/*
* [261021] 고정 주문 카드의 호버·클릭에 고객 주문 위젯과 같은 UI 사운드 재생
* @date 2026-10-21
*/

/*
* [261020] 고정 주문 카드의 재사용·개별 숨김 및 클릭 서빙 구현
* @date 2026-10-20
*/

/*
* [261020] 주문 모델의 손님 번호 표시 및 재료 목록의 서빙 클릭 가로채기 방지
* @date 2026-10-20
*/

/*
* [261016] 주문 모델 설정 시 요리 이름을 갱신하고 잘못된 모델은 문구를 비움
* @date 2026-10-16
*/

/*
* [261016] 서빙 버튼의 색상·활성 상태·입력 사운드 로직을 제거하고 카드 표시만 유지
* @date 2026-10-16
*/

/*
* [261006] 위젯 활성 상태 조회를 GetIsEnabled로 수정해 C3861 오류 해결
* [261006] 호버 시 SFX_Cook_FridgeOpen, 누름 시 SFX_Cook_CoinGain 재생
* [261006] 주문 버튼·서빙 문구 바인딩 및 BP 설정 색상으로 비활성·활성·호버 표시
* @date 2026-10-06
*/

/*
* [261001] Enter·Exit 완료 이벤트 전달 및 재생 중 호버 차단
* [261001] 외곽선·확대 처리를 SetHovered로 통합하고 중복 호버 적용 방지
* [261001] 호버 시 외곽선 표시와 확대, 이탈 시 숨김과 축소 및 엔트리 초기화 구현
* @date 2026-10-01
* [260923] 주문 엔트리의 음식 이미지, 스트레스 게이지, 재료 목록 설정
* [260923] 주문 목록 재생성 없이 스트레스 게이지만 갱신
* @date 2026-09-23
* [260928] 항목이 설정될 때 입장 애니메이션 재생, 퇴장 애니메이션 재생 함수 구현
* @date 2026-09-28
*/

#include "MetropiaOrderEntryWidget.h"

#include "Animation/WidgetAnimation.h"
#include "CommonListView.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/RetainerBox.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "Metropia/UI/Cooking/OrderInteractionController.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"
#include "Metropia/UI/Cooking/OrderListView/Model/IngredientEntryObject.h"
#include "Model/OrderEntryObject.h"

void UMetropiaOrderEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ResetHoverState();
	RegisterInteraction();
	if (IsValid(CommonListView_Ingredients))
	{
		// 재료 위에서 눌러도 바깥 주문 목록의 OnItemClicked로 전달한다.
		CommonListView_Ingredients->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UMetropiaOrderEntryWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	SetHovered(true);
}

void UMetropiaOrderEntryWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	SetHovered(false);
}

void UMetropiaOrderEntryWidget::SetFixedOrder(UOrderEntryObject* Order)
{
	if (IsValid(Order))
	{
		if (FixedOrder == Order && !bHideAfterExit)
		{
			UpdateStressValue(Order->StressValue);
			RegisterInteraction();
			return;
		}

		// 같은 자리에 새 손님이 오면 이전 퇴장을 중단하고 새 주문을 표시한다.
		bHideAfterExit = false;
		UnregisterInteraction();
		FixedOrder = Order;
		SetVisibility(ESlateVisibility::Visible);
		NativeOnListItemObjectSet(Order);
		RegisterInteraction();
		return;
	}

	if (bHideAfterExit)
	{
		return;
	}

	if (IsValid(FixedOrder))
	{
		UnregisterInteraction();
		bHideAfterExit = true;
		if (PlayExitAnimation(FixedOrder->bServeSucceeded) > 0.0f)
		{
			return;
		}
	}

	bHideAfterExit = false;
	FixedOrder = nullptr;
	SetVisibility(ESlateVisibility::Hidden);
}

FReply UMetropiaOrderEntryWidget::NativeOnMouseButtonDown(
	const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton
		&& GetIsEnabled() && IsValid(FixedOrder) && !bIsExiting && OnFixedOrderClicked.IsBound())
	{
		if (InteractionController.IsValid())
		{
			InteractionController->PlaySelectSound(this);
		}
		OnFixedOrderClicked.Broadcast(FixedOrder.Get());
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UMetropiaOrderEntryWidget::SetHovered(bool bHovered)
{
	RegisterInteraction();
	if (InteractionController.IsValid())
	{
		InteractionController->SetSourceHovered(this, bHovered && GetIsEnabled() && !bIsExiting);
	}
}

void UMetropiaOrderEntryWidget::ApplyOrderHovered(bool bHovered)
{
	if ((bHovered && (bIsExiting || ActivePresentationAnimation)) || bIsOrderHovered == bHovered)
	{
		return;
	}

	bIsOrderHovered = bHovered;
	// 손님 위젯에 포함된 엔트리는 부모가 사운드를 재생하므로 고정 카드에서만 재생한다.
	// [261021] 사운드는 입력을 합산한 공통 컨트롤러에서 한 번만 재생한다.

	if (IsValid(RetainerBox_Outline))
	{
		// 外곽선은 표시만 하고 서빙 클릭은 부모 위젯이 받는다.
		RetainerBox_Outline->SetVisibility(bHovered ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (bHovered)
		{
			RetainerBox_Outline->RequestRender();
		}
	}

	if (!bIsExiting && Animation_Hover)
	{
		if (bHovered)
		{
			PlayAnimationForward(Animation_Hover);
		}
		else
		{
			PlayAnimationReverse(Animation_Hover);
		}
	}
}

void UMetropiaOrderEntryWidget::NativeOnEntryReleased()
{
	UnregisterInteraction();
	StopPresentationAnimations();
	bIsExiting = false;
	ResetHoverState();
	IUserObjectListEntry::NativeOnEntryReleased();
}

void UMetropiaOrderEntryWidget::NativeDestruct()
{
	UnregisterInteraction();
	Super::NativeDestruct();
}

void UMetropiaOrderEntryWidget::RegisterInteraction()
{
	if (!IsValid(FixedOrder) || bHideAfterExit || bIsExiting)
	{
		return;
	}
	UOrderInteractionController* Controller = UOrderInteractionController::GetForPlayer(GetOwningPlayer());
	if (InteractionController.Get() != Controller)
	{
		UnregisterInteraction();
		InteractionController = Controller;
	}
	if (IsValid(Controller))
	{
		Controller->RegisterSource(this, FixedOrder->Customer.Get());
	}
}

void UMetropiaOrderEntryWidget::UnregisterInteraction()
{
	if (InteractionController.IsValid())
	{
		InteractionController->UnregisterSource(this);
	}
	InteractionController.Reset();
}

void UMetropiaOrderEntryWidget::ResetHoverState()
{
	bIsOrderHovered = false;

	if (Animation_Hover)
	{
		StopAnimation(Animation_Hover);
	}

	if (IsValid(Overlay_33))
	{
		Overlay_33->SetRenderScale(FVector2D(1.0f, 1.0f));
	}

	if (IsValid(RetainerBox_Outline))
	{
		RetainerBox_Outline->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UMetropiaOrderEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	ResetHoverState();
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	UOrderEntryObject* ModelObject = Cast<UOrderEntryObject>(ListItemObject);

	if (IsValid(Image_FoodIcon))
	{
		Image_FoodIcon->SetBrushFromTexture(IsValid(ModelObject) ? ModelObject->Image_Food.Get() : nullptr);
	}

	if (IsValid(TextBlock_FoodName))
	{
		TextBlock_FoodName->SetText(IsValid(ModelObject) ? ModelObject->FoodName : FText::GetEmpty());
	}

	if (IsValid(TextBlock_CustomerNumber))
	{
		TextBlock_CustomerNumber->SetText(IsValid(ModelObject) && ModelObject->CustomerNumber > 0
			? FText::AsNumber(ModelObject->CustomerNumber) : FText::GetEmpty());
	}

	UpdateStressValue(IsValid(ModelObject) ? ModelObject->StressValue : 0.0f);

	if (IsValid(CommonListView_Ingredients))
	{
		CommonListView_Ingredients->ClearListItems();

		if (IsValid(ModelObject))
		{
			for (const TObjectPtr<UIngredientEntryObject>& Ingredient : ModelObject->Model_Ingredients)
			{
				if (IsValid(Ingredient.Get()))
				{
					CommonListView_Ingredients->AddItem(Ingredient.Get());
				}
			}
		}
	}

	// 풀에서 재사용된 엔트리는 퇴장 애니메이션 끝 상태(크기 0)이므로 입장 애니메이션이 크기·투명도까지 되돌린다.
	if (bAnimateOnItemSet)
	{
		PlayEnterAnimation();
	}
}

void UMetropiaOrderEntryWidget::StopPresentationAnimations()
{
	// 중단된 애니메이션의 종료 알림을 새 표시·숨김 요청으로 처리하지 않는다.
	ActivePresentationAnimation = nullptr;
	if (Animation_Enter)
	{
		StopAnimation(Animation_Enter);
	}
	if (Animation_Exit)
	{
		StopAnimation(Animation_Exit);
	}
	if (Exit_Success)
	{
		StopAnimation(Exit_Success);
	}
	if (Exit_Fail)
	{
		StopAnimation(Exit_Fail);
	}
}

float UMetropiaOrderEntryWidget::PlayEnterAnimation()
{
	StopPresentationAnimations();
	ResetHoverState();
	bIsExiting = false;

	if (!Animation_Enter)
	{
		return 0.0f;
	}

	ActivePresentationAnimation = Animation_Enter;
	PlayAnimation(Animation_Enter);
	return Animation_Enter->GetEndTime() - Animation_Enter->GetStartTime();
}

float UMetropiaOrderEntryWidget::PlayExitAnimation(bool bServeSucceeded)
{
	StopPresentationAnimations();
	ResetHoverState();
	bIsExiting = true;

	UWidgetAnimation* ExitAnimation = bServeSucceeded ? Exit_Success.Get() : Exit_Fail.Get();
	if (!ExitAnimation)
	{
		ExitAnimation = Animation_Exit;
	}

	if (!ExitAnimation)
	{
		return 0.0f;
	}

	ActivePresentationAnimation = ExitAnimation;
	PlayAnimation(ExitAnimation);

	// 기본 재생 속도(1.0) 기준 길이
	return ExitAnimation->GetEndTime() - ExitAnimation->GetStartTime();
}

void UMetropiaOrderEntryWidget::OnAnimationFinished_Implementation(const UWidgetAnimation* Animation)
{
	Super::OnAnimationFinished_Implementation(Animation);

	if (ActivePresentationAnimation && Animation == ActivePresentationAnimation)
	{
		// 재생 중인 표시 애니메이션은 입장 또는 퇴장(Exit_Success·Exit_Fail·Animation_Exit) 중 하나다.
		const bool bExitAnimation = Animation != Animation_Enter;
		ActivePresentationAnimation = nullptr;
		if (bExitAnimation && bHideAfterExit)
		{
			bHideAfterExit = false;
			FixedOrder = nullptr;
			SetVisibility(ESlateVisibility::Hidden);
		}
		OnPresentationFinished.Broadcast(bExitAnimation);
		if (!bExitAnimation)
		{
			RegisterInteraction();
		}
	}
}

void UMetropiaOrderEntryWidget::UpdateStressValue(float StressValue)
{
	if (IsValid(GuageBar_Stress))
	{
		GuageBar_Stress->SetValue(FMath::Clamp(StressValue, 0.0f, 1.0f));
	}
}
