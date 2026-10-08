/*
* [260923] 주문 모델 목록 관리 및 CookingMainWidget ListView 동기화 구현
* [260923] 손님 도착 델리게이트 구독 및 주문 모델 생성
* [260923] 손님 목록을 통한 델리게이트 해제 책임 제거
* [260923] 약한 손님 참조로 주문 항목을 추적하고 퇴장 시 제거
* [260923] 1초마다 손님의 남은 인내심 비율을 주문 모델에 반영
* [260923] 주문 목록 증분 동기화와 표시 중인 게이지 직접 갱신
* @date 2026-09-23
* [260928] 주문 정의의 레시피 재료로 주문 엔트리 재료 목록 모델 생성
* [260928] 주문 제거 시 엔트리 퇴장 애니메이션이 끝난 뒤 ListView에서 제거
* @date 2026-09-28
*/

#include "CookingOrderWidgetController.h"

#include "CommonListView.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Cooking/MainOverlay/Order/Model/OrderEntryObject.h"
#include "Metropia/UI/Cooking/MainOverlay/Order/MetropiaOrderEntryWidget.h"
#include "Metropia/UI/Cooking/MainOverlay/CookingMainWidget.h"
#include "Metropia/UI/Cooking/OrderListView/Model/IngredientEntryObject.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"

UCookingOrderWidgetController::UCookingOrderWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCookingOrderWidgetController::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(StressUpdateTimer, this, &ThisClass::UpdateOrderStressValues, 1.0f, true);
	}

	RefreshOrders();
}

void UCookingOrderWidgetController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MainWidgetResolveTimer);
		World->GetTimerManager().ClearTimer(StressUpdateTimer);
	}

	OrderItems.Reset();
	CustomerOrders.Empty();

	Super::EndPlay(EndPlayReason);
}

void UCookingOrderWidgetController::SetOrders(const TArray<UOrderEntryObject*>& InOrders)
{
	OrderItems.Reset(InOrders.Num());
	for (UOrderEntryObject* Order : InOrders)
	{
		if (IsValid(Order))
		{
			OrderItems.AddUnique(Order);
		}
	}

	RefreshOrders();
}

void UCookingOrderWidgetController::AddOrder(UOrderEntryObject* Order)
{
	if (!IsValid(Order) || OrderItems.Contains(Order))
	{
		return;
	}

	OrderItems.Add(Order);
	RefreshOrders();
}

void UCookingOrderWidgetController::RemoveOrder(UOrderEntryObject* Order)
{
	if (!OrderItems.Contains(Order))
	{
		return;
	}

	// 표시 중인 엔트리가 있으면 퇴장 애니메이션이 끝난 뒤 목록에서 뺀다.
	const UCommonListView* OrdersListView = GetOrdersListView();
	UMetropiaOrderEntryWidget* EntryWidget = IsValid(OrdersListView)
		? OrdersListView->GetEntryWidgetFromItem<UMetropiaOrderEntryWidget>(Order)
		: nullptr;
	const float ExitDuration = IsValid(EntryWidget) ? EntryWidget->PlayExitAnimation() : 0.0f;

	UWorld* World = GetWorld();
	if (ExitDuration <= 0.0f || !IsValid(World))
	{
		OrderItems.Remove(Order);
		RefreshOrders();
		return;
	}

	FTimerHandle ExitTimerHandle;
	World->GetTimerManager().SetTimer(
		ExitTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this, WeakOrder = TWeakObjectPtr<UOrderEntryObject>(Order)]()
		{
			if (OrderItems.Remove(WeakOrder.Get()) > 0)
			{
				RefreshOrders();
			}
		}),
		ExitDuration,
		false);
}

void UCookingOrderWidgetController::ClearOrders()
{
	OrderItems.Reset();
	RefreshOrders();
}

void UCookingOrderWidgetController::RegisterCustomer(AMetropiaCookingCustomerCharacter* Customer)
{
	if (!IsValid(Customer))
	{
		return;
	}

	Customer->OnCustomerReachedTableSignature.AddUniqueDynamic(
		this,
		&ThisClass::HandleCustomerReachedTable);
	Customer->OnCustomerLeavedTableSignature.AddUniqueDynamic(
		this,
		&ThisClass::HandleCustomerLeavedTable);
}

void UCookingOrderWidgetController::HandleCustomerReachedTable(
	AMetropiaCookingCustomerCharacter* Customer, FMetropiaCookingOrderDef Order)
{
	if (!IsValid(Customer))
	{
		return;
	}

	const TWeakObjectPtr<AMetropiaCookingCustomerCharacter> CustomerKey(Customer);
	if (CustomerOrders.Contains(CustomerKey))
	{
		return;
	}

	UOrderEntryObject* OrderEntry = NewObject<UOrderEntryObject>(this);
	if (!IsValid(OrderEntry))
	{
		return;
	}

	OrderEntry->StressValue = 1.0f;
	OrderEntry->Image_Food = GetItemIcon(Order.ItemActor);
	OrderEntry->Model_Ingredients.Reset();

	// AddOrder 전에 채워야 엔트리 위젯의 NativeOnListItemObjectSet에서 재료 목록이 보인다.
	for (const TSubclassOf<AMetropiaItemActor>& IngredientClass : Order.Ingredients)
	{
		UIngredientEntryObject* IngredientEntry = NewObject<UIngredientEntryObject>(OrderEntry);
		IngredientEntry->Image_Ingredient = GetItemIcon(IngredientClass);
		OrderEntry->Model_Ingredients.Add(IngredientEntry);
	}

	CustomerOrders.Add(CustomerKey, TWeakObjectPtr<UOrderEntryObject>(OrderEntry));
	AddOrder(OrderEntry);
}

void UCookingOrderWidgetController::HandleCustomerLeavedTable(
	AMetropiaCookingCustomerCharacter* Customer, FMetropiaCookingOrderDef /*Order*/)
{
	const TWeakObjectPtr<AMetropiaCookingCustomerCharacter> CustomerKey(Customer);
	if (const TWeakObjectPtr<UOrderEntryObject>* OrderEntry = CustomerOrders.Find(CustomerKey))
	{
		UOrderEntryObject* Entry = OrderEntry->Get();
		CustomerOrders.Remove(CustomerKey);
		RemoveOrder(Entry);
	}
}

void UCookingOrderWidgetController::UpdateOrderStressValues()
{
	if (CustomerOrders.IsEmpty())
	{
		return;
	}

	for (const auto& CustomerOrder : CustomerOrders)
	{
		AMetropiaCookingCustomerCharacter* Customer = CustomerOrder.Key.Get();
		UOrderEntryObject* OrderEntry = CustomerOrder.Value.Get();
		if (IsValid(Customer) && IsValid(OrderEntry))
		{
			OrderEntry->StressValue = Customer->GetRemainingPatienceRatio();
		}
	}

	RefreshOrders();
}

void UCookingOrderWidgetController::RefreshOrders()
{
	for (auto It = CustomerOrders.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || !It.Value().IsValid() || !OrderItems.Contains(It.Value().Get()))
		{
			if (!It.Key().IsValid())
			{
				OrderItems.Remove(It.Value().Get());
			}
			It.RemoveCurrent();
		}
	}
	OrderItems.RemoveAll([](const TObjectPtr<UOrderEntryObject>& Order)
	{
		return !IsValid(Order.Get());
	});

	if (!HasBegunPlay())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	if (UCommonListView* OrdersListView = GetOrdersListView())
	{
		const TArray<UObject*> ExistingItems = OrdersListView->GetListItems();
		for (UObject* ExistingItem : ExistingItems)
		{
			if (!OrderItems.Contains(Cast<UOrderEntryObject>(ExistingItem)))
			{
				OrdersListView->RemoveItem(ExistingItem);
			}
		}

		for (const TObjectPtr<UOrderEntryObject>& Order : OrderItems)
		{
			if (!ExistingItems.Contains(Order.Get()))
			{
				OrdersListView->AddItem(Order.Get());
			}

			if (UMetropiaOrderEntryWidget* EntryWidget =
				OrdersListView->GetEntryWidgetFromItem<UMetropiaOrderEntryWidget>(Order.Get()))
			{
				EntryWidget->UpdateStressValue(Order->StressValue);
			}
		}

		World->GetTimerManager().ClearTimer(MainWidgetResolveTimer);
		return;
	}

	// HUD와 BindWidget 준비가 늦어지면 보관 중인 목록을 준비 직후 반영한다.
	if (!World->GetTimerManager().IsTimerActive(MainWidgetResolveTimer))
	{
		World->GetTimerManager().SetTimer(
			MainWidgetResolveTimer, this, &ThisClass::RefreshOrders, 0.1f, true);
	}
}

UCommonListView* UCookingOrderWidgetController::GetOrdersListView() const
{
	const APlayerController* OwningPlayer = Cast<APlayerController>(GetOwner());
	const AMetropiaHUD* HUD = IsValid(OwningPlayer) ? Cast<AMetropiaHUD>(OwningPlayer->GetHUD()) : nullptr;
	const UCookingMainWidget* MainWidget = IsValid(HUD) ? Cast<UCookingMainWidget>(HUD->WidgetOverlay) : nullptr;
	return IsValid(MainWidget) ? MainWidget->GetOrdersListView() : nullptr;
}

UTexture2D* UCookingOrderWidgetController::GetItemIcon(TSubclassOf<AMetropiaItemActor> ItemClass)
{
	AMetropiaItemActor* ItemDefaultObject = ItemClass.GetDefaultObject();
	if (!IsValid(ItemDefaultObject) || !IsValid(ItemDefaultObject->GetItemComponent()))
	{
		return nullptr;
	}

	const FInv_ItemManifest Manifest = ItemDefaultObject->GetItemComponent()->GetItemManifest();
	const FInv_ImageFragment* ImageFragment = UMetropiaBlueprintFunctionLibrary::FindIconFragmentOrNull(Manifest);
	return ImageFragment ? ImageFragment->GetIcon() : nullptr;
}
