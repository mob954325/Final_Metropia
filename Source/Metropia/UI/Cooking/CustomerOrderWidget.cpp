/*
* [261021] 손님 몸체와 주문 위젯의 호버 입력을 공통 원본으로 처리
* @date 2026-10-21
*/

/*
* [261021] 호버 입력 추적과 요리 소지 조건에 따른 실제 연출 적용을 구분
* @date 2026-10-21
*/

/*
* [261021] 원형 아이콘의 호버·아웃라인·사운드·전달 요청을 HUD 공통 객체와 동기화
* @date 2026-10-21
*/

/*
* [261021] 고객 주문의 호버·클릭 UI 카테고리에 맞춰 PlayUISound 사용
* @date 2026-10-21
*/

/*
* [261021] 고객 주문의 호버·클릭 UI 카테고리에 맞춰 PlayUISound 사용
* @date 2026-10-21
*/

/*
* [261021] 주문 엔트리 모델·호버·표시 전환과 독립 서빙 버튼 연동 제거
* @date 2026-10-21
* 이전 엔트리·버튼 처리 주석 기록:
* 손님 위젯은 주문 갱신이 아니라 실제 표시 요청에서 Enter를 재생한다.
* 누름 사운드는 독립 버튼이 재생하고, 부모는 기존 서빙 요청을 실행한다.
*/

/*
* [261020] 손님 머리 위 주문과 하위 주문 모델에 배정된 테이블 번호 표시
* @date 2026-10-20
*/

/*
* [261016] 손님 위젯에서 생성하는 주문 모델에도 실제 요리 이름 설정
* @date 2026-10-16
*/

/*
* [261020] ShowOrder에서 Anim_Popup(BindWidgetAnimOptional) 재생
* @date 2026-10-20
*/

/*
* [261016] 서빙 가능한 좌클릭의 누름·뗌을 BP 연출 이벤트로 전달
* [261016] 서빙 실행 시점을 마우스 Down에서 같은 아이콘 위 Up으로 변경
* @date 2026-10-16
*/

/*
* [261016] 독립 서빙 버튼 클릭을 TryServeOrder에 연결하고 활성 조건·호버 사운드 동기화
* @date 2026-10-16
*/

/*
* [261016] 주문 엔트리의 서빙 버튼 API 의존을 제거하고 원형 아이콘 입력 사운드는 부모에서 유지
* @date 2026-10-16
*/

/*
* [261016] 엔트리 없이 원형 음식 이미지·인내심 게이지를 갱신하고 서빙 입력 사운드 유지
* @date 2026-10-16
*/

/*
* [261006] 부모가 받은 주문 누름을 엔트리의 SFX 재생 함수로 전달
* [261006] 음식 소지 여부에 따른 HitTest 차단과 주문 버튼 활성 상태 동기화
* @date 2026-10-06
*/

/*
* [261001] 표시 시 Enter, 숨김 시 Exit 완료 후 숨김 및 전환 중 히트 테스트 차단
* [261001] 서빙 클릭을 받는 부모에서 엔트리의 외곽선·확대 호버 상태 전달
* [261001] 손님 주문(음식·재료)을 엔트리 위젯에 채우고, 스트레스 게이지를 손님 인내심에 맞춰 갱신
* [261001] 엔트리 하위 위젯이 클릭을 가로채지 않도록 히트 테스트에서 제외
* @date 2026-10-01
*/

#include "CustomerOrderWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Components/RetainerBox.h"
#include "Components/TextBlock.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Components/UI/Cooking/Order/CookingOrderWidgetController.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/UI/Cooking/OrderInteractionController.h"
#include "Metropia/UI/Common/ThrottleBar/MetropiaThrottleBarWidget.h"

void UCustomerOrderWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 엔트리 안의 재료 목록 등이 마우스 입력을 먼저 받으면 서빙 클릭이 이 위젯까지 오지 않는다.
	// [261021] 엔트리는 제거했으며 원형 아이콘의 표시 요소만 입력에서 제외한다.
	if (IsValid(Image_FoodIcon))
	{
		Image_FoodIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (IsValid(ThrottleBar_Patience))
	{
		ThrottleBar_Patience->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	SetVisibility(ESlateVisibility::Hidden);
	RefreshInteractionState();
}

void UCustomerOrderWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshInteractionState();

	if (IsValid(ThrottleBar_Patience) && Customer.IsValid())
	{
		ThrottleBar_Patience->SetProgress(Customer->GetRemainingPatienceRatio());
	}
}

void UCustomerOrderWidget::SetCustomer(AMetropiaCookingCustomerCharacter* InCustomer)
{
	if (Customer.Get() != InCustomer)
	{
		UnregisterInteraction();
	}
	Customer = InCustomer;
	RefreshCustomerNumber();
	if (!Customer.IsValid())
	{
		bOrderShown = false;
		SetVisibility(ESlateVisibility::Hidden);
	}
	RefreshInteractionState();
}

void UCustomerOrderWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (IsValid(RetainerBox_Outline))
	{
		RetainerBox_Outline->SetVisibility(ESlateVisibility::Hidden);
	}
	RegisterInteraction();
}

void UCustomerOrderWidget::NativeDestruct()
{
	UnregisterInteraction();
	Super::NativeDestruct();
}

void UCustomerOrderWidget::RegisterInteraction()
{
	if (!bOrderShown || !Customer.IsValid())
	{
		UnregisterInteraction();
		return;
	}
	UOrderInteractionController* Controller = UOrderInteractionController::GetForPlayer(GetCookingPlayerController());
	if (InteractionController.Get() != Controller)
	{
		UnregisterInteraction();
		InteractionController = Controller;
	}
	if (IsValid(Controller))
	{
		Controller->RegisterSource(this, Customer.Get());
	}
}

void UCustomerOrderWidget::UnregisterInteraction()
{
	if (InteractionController.IsValid())
	{
		InteractionController->UnregisterSource(this);
	}
	InteractionController.Reset();
	ApplyOrderHovered(false);
}

void UCustomerOrderWidget::ApplyOrderHovered(bool bHovered)
{
	bHovered = bHovered && bOrderShown && Customer.IsValid();
	if (bOrderHovered == bHovered)
	{
		return;
	}
	bOrderHovered = bHovered;
	if (IsValid(RetainerBox_Outline))
	{
		RetainerBox_Outline->SetVisibility(bHovered ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (bHovered)
		{
			RetainerBox_Outline->RequestRender();
		}
	}
	if (Anim_Hover)
	{
		StopAnimation(Anim_Hover);
	}
	if (Anim_Unhover)
	{
		StopAnimation(Anim_Unhover);
	}
	UWidgetAnimation* Animation = bHovered ? Anim_Hover.Get() : Anim_Unhover.Get();
	if (Animation)
	{
		PlayAnimation(Animation);
	}
}

void UCustomerOrderWidget::ShowOrder()
{
	if (bOrderShown)
	{
		return;
	}

	// SetOrder 시점에는 아직 테이블을 배정받지 않았을 수 있다.
	RefreshOrder();
	bOrderShown = true;
	RefreshInteractionState();
	if (IsValid(Anim_Popup))
	{
		PlayAnimation(Anim_Popup);
	}
}

void UCustomerOrderWidget::HideOrder()
{
	if (!bOrderShown)
	{
		return;
	}

	bOrderShown = false;
	bOrderPressed = false;
	UnregisterInteraction();
	SetVisibility(ESlateVisibility::Hidden);
	OnOrderHidden.Broadcast();
}

AMeropiaCookingPlayerController* UCustomerOrderWidget::GetCookingPlayerController() const
{
	// 월드 위젯은 OwningPlayer가 없을 수 있으므로 로컬 플레이어를 사용한다.
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController))
	{
		PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	}
	return Cast<AMeropiaCookingPlayerController>(PlayerController);
}

bool UCustomerOrderWidget::HasHeldFood() const
{
	const UOrderInteractionController* Controller = UOrderInteractionController::GetForPlayer(GetCookingPlayerController());
	return IsValid(Controller) && Controller->HasHeldFood();
}

void UCustomerOrderWidget::RefreshInteractionState()
{
	RegisterInteraction();
	// 음식이 없어도 호버는 허용하고, 실제 누름·서빙은 음식 소지 조건으로 제한한다.
	// [261021] 마우스 위치만 추적하며, 실제 호버 연출·사운드는 공통 컨트롤러에서 요리 소지 시에만 허용한다.
	const bool bCanInteract = bOrderShown && Customer.IsValid();
	if (bOrderShown)
	{
		const ESlateVisibility DesiredVisibility = bCanInteract
			? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible;
		if (GetVisibility() != DesiredVisibility)
		{
			SetVisibility(DesiredVisibility);
		}
	}
}

void UCustomerOrderWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	// 독립 버튼이 있으면 버튼 자체의 호버 사운드만 사용한다.
	// [261021] 독립 버튼을 제거하여 원형 아이콘의 호버 사운드를 직접 재생한다.
	// [261021] 공통 컨트롤러가 양쪽 호버와 사운드를 함께 처리한다.
	RegisterInteraction();
	if (InteractionController.IsValid())
	{
		InteractionController->SetSourceHovered(this, GetIsEnabled());
	}
}

void UCustomerOrderWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	// 누른 채 이탈하면 뗌 이벤트가 오지 않으므로 상태만 비우고, 복귀 연출은 BP 이탈 이벤트가 맡는다.
	// [261021] BP의 직접 이탈 처리를 공통 호버로 옮겼으므로 누름 취소 시 복귀 이벤트를 명시한다.
	if (bOrderPressed)
	{
		OnOrderReleased();
	}
	bOrderPressed = false;
	if (InteractionController.IsValid())
	{
		InteractionController->SetSourceHovered(this, false);
	}
}

AMetropiaCookingCustomerCharacter* UCustomerOrderWidget::GetCustomer() const
{
	return Customer.Get();
}

void UCustomerOrderWidget::RefreshCustomerNumber()
{
	const AMeropiaCookingCustomerTableActor* Table = Customer.IsValid() ? Customer->GetAssignedTable() : nullptr;
	const int32 CustomerNumber = IsValid(Table) ? Table->GetCustomerNumber() : 0;
	if (IsValid(TextBlock_CustomerNumber))
	{
		TextBlock_CustomerNumber->SetText(CustomerNumber > 0 ? FText::AsNumber(CustomerNumber) : FText::GetEmpty());
	}
}

void UCustomerOrderWidget::RefreshOrder()
{
	RefreshCustomerNumber();
	if (!Customer.IsValid())
	{
		return;
	}

	const FMetropiaCookingOrderDef Order = Customer->GetOrder();
	if (IsValid(Image_FoodIcon))
	{
		Image_FoodIcon->SetBrushFromTexture(UCookingOrderWidgetController::GetItemIcon(Order.ItemActor));
	}
	if (IsValid(ThrottleBar_Patience))
	{
		ThrottleBar_Patience->SetProgress(Customer->GetRemainingPatienceRatio());
	}
	// 목록 밖에서도 엔트리 위젯이 모델을 받는 경로는 이 함수뿐이다.
	// 주문 갱신으로 엔트리 상태가 초기화돼도 현재 부모의 호버는 유지한다.
	// 음식 소지 여부에 따른 입력 가능 상태도 함께 적용한다.
	// [261021] 엔트리 모델 전달을 제거하고 원형 아이콘의 입력 상태만 갱신한다.
	RefreshInteractionState();
}

bool UCustomerOrderWidget::TryServeOrder()
{
	if (!bOrderShown || !HasHeldFood())
	{
		return false;
	}

	RegisterInteraction();
	const bool bServed = InteractionController.IsValid() && Customer.IsValid()
		&& InteractionController->RequestServe(Customer.Get());
	RefreshInteractionState();
	return bServed;
}

FReply UCustomerOrderWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || !bOrderShown || !HasHeldFood())
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	if (IsValid(Image_FoodIcon))
	{
		RegisterInteraction();
		if (InteractionController.IsValid())
		{
			InteractionController->PlaySelectSound(this);
		}
	}
	// 서빙은 같은 아이콘 위에서 뗄 때 실행한다. 누를 때는 눌림 연출만 시작한다.
	bOrderPressed = true;
	OnOrderPressed();
	// 서빙 전이어도 주문 클릭이 게임 입력으로 전달되지 않게 소비한다.
	return FReply::Handled();
}

FReply UCustomerOrderWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bOrderPressed && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bOrderPressed = false;
		// 서빙이 성공하면 위젯이 숨겨질 수 있으므로 서빙 전에 뗌 연출을 시작한다.
		OnOrderReleased();
		TryServeOrder();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UCustomerOrderWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
