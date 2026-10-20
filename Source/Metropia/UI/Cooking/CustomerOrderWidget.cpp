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
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Components/UI/Cooking/Order/CookingOrderWidgetController.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Common/ThrottleBar/MetropiaThrottleBarWidget.h"
#include "Metropia/UI/Cooking/MainOverlay/Order/MetropiaOrderEntryWidget.h"
#include "Metropia/UI/Cooking/MainOverlay/Order/MetropiaServeButtonWidget.h"
#include "Metropia/UI/Cooking/MainOverlay/Order/Model/OrderEntryObject.h"
#include "Metropia/UI/Cooking/OrderListView/Model/IngredientEntryObject.h"

void UCustomerOrderWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 엔트리 안의 재료 목록 등이 마우스 입력을 먼저 받으면 서빙 클릭이 이 위젯까지 오지 않는다.
	if (IsValid(OrderEntryWidget))
	{
		OrderEntryWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		// 손님 위젯은 주문 갱신이 아니라 실제 표시 요청에서 Enter를 재생한다.
		OrderEntryWidget->SetAnimateOnItemSet(false);
		OrderEntryWidget->OnPresentationFinished.AddUObject(this, &ThisClass::HandlePresentationFinished);
	}
	if (IsValid(Image_FoodIcon))
	{
		Image_FoodIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (IsValid(ThrottleBar_Patience))
	{
		ThrottleBar_Patience->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (IsValid(WBP_ServeButton))
	{
		WBP_ServeButton->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WBP_ServeButton->OnServeClicked.AddUniqueDynamic(this, &ThisClass::HandleServeButtonClicked);
	}
	SetVisibility(ESlateVisibility::Hidden);
	RefreshInteractionState();
}

void UCustomerOrderWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshInteractionState();

	if (IsValid(OrderEntryWidget) && Customer.IsValid())
	{
		OrderEntryWidget->UpdateStressValue(Customer->GetRemainingPatienceRatio());
	}
	if (IsValid(ThrottleBar_Patience) && Customer.IsValid())
	{
		ThrottleBar_Patience->SetProgress(Customer->GetRemainingPatienceRatio());
	}
}

void UCustomerOrderWidget::SetCustomer(AMetropiaCookingCustomerCharacter* InCustomer)
{
	Customer = InCustomer;
	RefreshCustomerNumber();
	if (!Customer.IsValid())
	{
		bOrderShown = false;
		bPresentationTransitioning = false;
		SetVisibility(ESlateVisibility::Hidden);
	}
	RefreshInteractionState();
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
	bPresentationTransitioning = true;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	RefreshInteractionState();
	if (IsValid(Anim_Popup))
	{
		PlayAnimation(Anim_Popup);
	}
	if (!IsValid(OrderEntryWidget) || OrderEntryWidget->PlayEnterAnimation() <= 0.0f)
	{
		HandlePresentationFinished(false);
	}
}

void UCustomerOrderWidget::HideOrder()
{
	if (!bOrderShown)
	{
		return;
	}

	bOrderShown = false;
	bPresentationTransitioning = true;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	RefreshInteractionState();
	if (!IsValid(OrderEntryWidget) || OrderEntryWidget->PlayExitAnimation() <= 0.0f)
	{
		HandlePresentationFinished(true);
	}
}

void UCustomerOrderWidget::HandlePresentationFinished(bool bExitAnimation)
{
	if (!bPresentationTransitioning || bExitAnimation == bOrderShown)
	{
		return;
	}

	bPresentationTransitioning = false;
	if (bExitAnimation)
	{
		SetVisibility(ESlateVisibility::Hidden);
		OnOrderHidden.Broadcast();
	}
	RefreshInteractionState();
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
	const AMeropiaCookingPlayerController* PlayerController = GetCookingPlayerController();
	const AMeropiaCookingLevelCharacter* PlayerCharacter = IsValid(PlayerController)
		? PlayerController->GetPawn<AMeropiaCookingLevelCharacter>() : nullptr;
	const UMeropiaCookingHeldItemComponent* HeldComponent = IsValid(PlayerCharacter)
		? PlayerCharacter->GetHeldItemComponent() : nullptr;
	if (!IsValid(HeldComponent))
	{
		return false;
	}

	const FGameplayTag FoodRootTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Foods"), false);
	for (const AMeropiaCookingItemActor* Item : HeldComponent->GetHeldAllItem())
	{
		if (IsValid(Item) && IsValid(Item->GetItemComponent()) && FoodRootTag.IsValid()
			&& Item->GetItemComponent()->GetItemManifest().GetItemType().MatchesTag(FoodRootTag))
		{
			return true;
		}
	}
	return false;
}

void UCustomerOrderWidget::RefreshInteractionState()
{
	const bool bCanInteract = bOrderShown && !bPresentationTransitioning && Customer.IsValid() && HasHeldFood();
	if (IsValid(WBP_ServeButton))
	{
		WBP_ServeButton->SetServeButtonEnabled(bCanInteract);
	}
	if (bOrderShown && !bPresentationTransitioning)
	{
		const ESlateVisibility DesiredVisibility = bCanInteract
			? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible;
		if (GetVisibility() != DesiredVisibility)
		{
			SetVisibility(DesiredVisibility);
		}
	}
	if (IsValid(OrderEntryWidget))
	{
		OrderEntryWidget->SetHovered(bCanInteract && IsHovered());
	}
}

void UCustomerOrderWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	if (bOrderShown && !bPresentationTransitioning && HasHeldFood() && IsValid(OrderEntryWidget))
	{
		OrderEntryWidget->SetHovered(true);
	}
	// 독립 버튼이 있으면 버튼 자체의 호버 사운드만 사용한다.
	if (!IsValid(WBP_ServeButton) && bOrderShown && !bPresentationTransitioning && HasHeldFood()
		&& (IsValid(Image_FoodIcon) || IsValid(OrderEntryWidget)))
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::UI_Hover, FVector::ZeroVector);
	}
}

void UCustomerOrderWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	// 누른 채 이탈하면 뗌 이벤트가 오지 않으므로 상태만 비우고, 복귀 연출은 BP 이탈 이벤트가 맡는다.
	bOrderPressed = false;
	if (IsValid(OrderEntryWidget))
	{
		OrderEntryWidget->SetHovered(false);
	}
}

AMetropiaCookingCustomerCharacter* UCustomerOrderWidget::GetCustomer() const
{
	return Customer.Get();
}

int32 UCustomerOrderWidget::RefreshCustomerNumber()
{
	const AMeropiaCookingCustomerTableActor* Table = Customer.IsValid() ? Customer->GetAssignedTable() : nullptr;
	const int32 CustomerNumber = IsValid(Table) ? Table->GetCustomerNumber() : 0;
	if (IsValid(TextBlock_CustomerNumber))
	{
		TextBlock_CustomerNumber->SetText(CustomerNumber > 0 ? FText::AsNumber(CustomerNumber) : FText::GetEmpty());
	}
	return CustomerNumber;
}

void UCustomerOrderWidget::RefreshOrder()
{
	const int32 CustomerNumber = RefreshCustomerNumber();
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
	if (!IsValid(OrderEntryWidget))
	{
		OrderEntry = nullptr;
		RefreshInteractionState();
		return;
	}

	OrderEntry = NewObject<UOrderEntryObject>(this);
	OrderEntry->CustomerNumber = CustomerNumber;
	OrderEntry->StressValue = Customer->GetRemainingPatienceRatio();
	OrderEntry->Image_Food = UCookingOrderWidgetController::GetItemIcon(Order.ItemActor);
	OrderEntry->FoodName = UCookingOrderWidgetController::GetItemName(this, Order.ItemActor);
	if (!IsValid(OrderEntry->Image_Food))
	{
		UE_LOG(LogTemp, Warning, TEXT("UCustomerOrderWidget::RefreshOrder has no food icon. Customer=%s"), *GetNameSafe(Customer.Get()));
	}

	for (const TSubclassOf<AMetropiaItemActor>& IngredientClass : Order.Ingredients)
	{
		UIngredientEntryObject* IngredientEntry = NewObject<UIngredientEntryObject>(OrderEntry);
		IngredientEntry->Image_Ingredient = UCookingOrderWidgetController::GetItemIcon(IngredientClass);
		OrderEntry->Model_Ingredients.Add(IngredientEntry);
	}

	// 목록 밖에서도 엔트리 위젯이 모델을 받는 경로는 이 함수뿐이다.
	OrderEntryWidget->NativeOnListItemObjectSet(OrderEntry);
	// 주문 갱신으로 엔트리 상태가 초기화돼도 현재 부모의 호버는 유지한다.
	// 음식 소지 여부에 따른 입력 가능 상태도 함께 적용한다.
	RefreshInteractionState();
}

void UCustomerOrderWidget::HandleServeButtonClicked()
{
	// 누름 사운드는 독립 버튼이 재생하고, 부모는 기존 서빙 요청을 실행한다.
	TryServeOrder();
}

bool UCustomerOrderWidget::TryServeOrder()
{
	if (!bOrderShown || bPresentationTransitioning || !HasHeldFood())
	{
		return false;
	}

	AMeropiaCookingPlayerController* PlayerController = GetCookingPlayerController();
	const bool bServed = IsValid(PlayerController) && Customer.IsValid()
		&& PlayerController->RequestServeCustomer(Customer.Get());
	RefreshInteractionState();
	return bServed;
}

FReply UCustomerOrderWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || !bOrderShown || bPresentationTransitioning || !HasHeldFood())
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	if (IsValid(Image_FoodIcon) || IsValid(OrderEntryWidget))
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::UI_Select, FVector::ZeroVector);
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
