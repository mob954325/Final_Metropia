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
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"
#include "Metropia/UI/Cooking/OrderListView/Model/IngredientEntryObject.h"
#include "Model/OrderEntryObject.h"

void UMetropiaOrderEntryWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	UpdateOrderButtonColor();
}

void UMetropiaOrderEntryWidget::SetOrderButtonEnabled(bool bEnabled)
{
	if (bOrderButtonEnabled == bEnabled)
	{
		return;
	}
	bOrderButtonEnabled = bEnabled;
	if (!bEnabled)
	{
		SetHovered(false);
	}
	UpdateOrderButtonColor();
}

void UMetropiaOrderEntryWidget::UpdateOrderButtonColor()
{
	if (IsValid(Image_OrderButton))
	{
		const FLinearColor Color = !bOrderButtonEnabled ? OrderButtonDisabledColor
			: (bIsOrderHovered ? OrderButtonHoveredColor : OrderButtonActiveColor);
		Image_OrderButton->SetColorAndOpacity(Color);
	}
}

void UMetropiaOrderEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ResetHoverState();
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

FReply UMetropiaOrderEntryWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		PlayPressedSound();
	}

	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UMetropiaOrderEntryWidget::PlayPressedSound()
{
	if (!GetIsEnabled() || !bOrderButtonEnabled || bIsExiting || ActivePresentationAnimation)
	{
		return;
	}

	UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_CoinGain, FVector::ZeroVector);
}

void UMetropiaOrderEntryWidget::SetHovered(bool bHovered)
{
	bHovered = bHovered && bOrderButtonEnabled;
	if ((bHovered && (bIsExiting || ActivePresentationAnimation)) || bIsOrderHovered == bHovered)
	{
		return;
	}

	bIsOrderHovered = bHovered;
	UpdateOrderButtonColor();
	if (bHovered)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_FridgeOpen, FVector::ZeroVector);
	}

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
	StopPresentationAnimations();
	bIsExiting = false;
	bOrderButtonEnabled = true;
	ResetHoverState();
	IUserObjectListEntry::NativeOnEntryReleased();
}

void UMetropiaOrderEntryWidget::ResetHoverState()
{
	bIsOrderHovered = false;
	UpdateOrderButtonColor();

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

float UMetropiaOrderEntryWidget::PlayExitAnimation()
{
	StopPresentationAnimations();
	ResetHoverState();
	bIsExiting = true;

	if (!Animation_Exit)
	{
		return 0.0f;
	}

	ActivePresentationAnimation = Animation_Exit;
	PlayAnimation(Animation_Exit);

	// 기본 재생 속도(1.0) 기준 길이
	return Animation_Exit->GetEndTime() - Animation_Exit->GetStartTime();
}

void UMetropiaOrderEntryWidget::OnAnimationFinished_Implementation(const UWidgetAnimation* Animation)
{
	Super::OnAnimationFinished_Implementation(Animation);

	if (ActivePresentationAnimation && Animation == ActivePresentationAnimation)
	{
		const bool bExitAnimation = Animation == Animation_Exit;
		ActivePresentationAnimation = nullptr;
		OnPresentationFinished.Broadcast(bExitAnimation);
	}
}

void UMetropiaOrderEntryWidget::UpdateStressValue(float StressValue)
{
	if (IsValid(GuageBar_Stress))
	{
		GuageBar_Stress->SetValue(FMath::Clamp(StressValue, 0.0f, 1.0f));
	}
}
