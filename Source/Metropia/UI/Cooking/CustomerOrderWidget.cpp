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

#include "Engine/Texture2D.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Components/UI/Cooking/Order/CookingOrderWidgetController.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/UI/Cooking/MainOverlay/Order/MetropiaOrderEntryWidget.h"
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
}

void UCustomerOrderWidget::SetCustomer(AMetropiaCookingCustomerCharacter* InCustomer)
{
	Customer = InCustomer;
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

	bOrderShown = true;
	bPresentationTransitioning = true;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	RefreshInteractionState();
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
		OrderEntryWidget->SetOrderButtonEnabled(bCanInteract);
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
}

void UCustomerOrderWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	if (IsValid(OrderEntryWidget))
	{
		OrderEntryWidget->SetHovered(false);
	}
}

AMetropiaCookingCustomerCharacter* UCustomerOrderWidget::GetCustomer() const
{
	return Customer.Get();
}

void UCustomerOrderWidget::RefreshOrder()
{
	if (!IsValid(OrderEntryWidget) || !Customer.IsValid())
	{
		return;
	}

	const FMetropiaCookingOrderDef Order = Customer->GetOrder();

	OrderEntry = NewObject<UOrderEntryObject>(this);
	OrderEntry->StressValue = Customer->GetRemainingPatienceRatio();
	OrderEntry->Image_Food = UCookingOrderWidgetController::GetItemIcon(Order.ItemActor);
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

	if (IsValid(OrderEntryWidget))
	{
		OrderEntryWidget->PlayPressedSound();
	}
	TryServeOrder();
	// 서빙이 거절되어도 주문 클릭이 게임 입력으로 전달되지 않게 소비한다.
	return FReply::Handled();
}

FReply UCustomerOrderWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
