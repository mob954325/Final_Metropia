/*
* [261020] 테이블 번호를 주문 모델에 전달하고 목록 항목 클릭을 기존 서빙 요청에 연결
* @date 2026-10-20
*/

/*
* [261016] 아이템 카탈로그의 표시 이름을 우선 조회해 주문 모델의 요리 이름에 반영
* @date 2026-10-16
*/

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
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "ItemSubsystem/Inv_ItemSubsystemTypes.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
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

	if (UCommonListView* OrdersListView = GetOrdersListView())
	{
		OrdersListView->OnItemClicked().RemoveAll(this);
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

	const AMeropiaCookingCustomerTableActor* Table = Customer->GetAssignedTable();
	OrderEntry->CustomerNumber = IsValid(Table) ? Table->GetCustomerNumber() : 0;
	OrderEntry->StressValue = 1.0f;
	OrderEntry->Image_Food = GetItemIcon(Order.ItemActor);
	OrderEntry->FoodName = GetItemName(this, Order.ItemActor);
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

void UCookingOrderWidgetController::HandleOrderClicked(UObject* Item)
{
	UOrderEntryObject* OrderEntry = Cast<UOrderEntryObject>(Item);
	if (!IsValid(OrderEntry))
	{
		return;
	}

	// 퇴장 중인 항목은 이미 맵에서 제거되므로 서빙 대상으로 다시 선택되지 않는다.
	const TWeakObjectPtr<AMetropiaCookingCustomerCharacter>* Customer =
		CustomerOrders.FindKey(TWeakObjectPtr<UOrderEntryObject>(OrderEntry));
	AMeropiaCookingPlayerController* PlayerController = Cast<AMeropiaCookingPlayerController>(GetOwner());
	if (Customer && Customer->IsValid() && IsValid(PlayerController)
		&& PlayerController->RequestServeCustomer(Customer->Get()))
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::UI_Select, FVector::ZeroVector);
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
		OrdersListView->SetVisibility(ESlateVisibility::Visible);
		if (!OrdersListView->OnItemClicked().IsBoundToObject(this))
		{
			OrdersListView->OnItemClicked().AddUObject(this, &ThisClass::HandleOrderClicked);
		}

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

FText UCookingOrderWidgetController::GetItemName(const UObject* WorldContextObject, TSubclassOf<AMetropiaItemActor> ItemClass)
{
	const AMetropiaItemActor* ItemDefaultObject = ItemClass.GetDefaultObject();
	if (!IsValid(ItemDefaultObject) || !IsValid(ItemDefaultObject->GetItemComponent()))
	{
		return FText::GetEmpty();
	}

	const FInv_ItemManifest& Manifest = ItemDefaultObject->GetItemComponent()->GetItemManifest();
	const UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	const AMeropiaCookingGameMode* GameMode = IsValid(World)
		? World->GetAuthGameMode<AMeropiaCookingGameMode>() : nullptr;
	if (const FInv_ItemBridgeFragment* BridgeFragment = Manifest.GetFragmentOfType<FInv_ItemBridgeFragment>())
	{
		if (IsValid(GameMode))
		{
			const FText CatalogName = GameMode->FindItemName(BridgeFragment->GetExternalItemId());
			if (!CatalogName.IsEmpty())
			{
				return CatalogName;
			}
		}
	}

	const FInv_TextFragment* NameFragment = UMetropiaBlueprintFunctionLibrary::FindTextFragmentByTagOrNull(
		Manifest, FragmentTags::ItemNameFragment);
	return NameFragment ? NameFragment->GetText() : FText::GetEmpty();
}
