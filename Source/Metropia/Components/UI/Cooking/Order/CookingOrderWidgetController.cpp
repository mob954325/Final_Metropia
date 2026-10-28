/*
* [261027] 재료 타입별 주문 재료 아이콘 배경 Brush 색상 적용
* @date 2026-10-27
*/

/*
* [261021] 손님 퇴장 시 서빙 성공 여부를 주문 모델에 기록해 카드 퇴장 애니메이션 선택에 사용
* @date 2026-10-21
*/

/*
* [261021] 주문 모델에 손님 연결 및 서빙 요청을 HUD 공통 객체로 전달
* @date 2026-10-21
*/

/*
* [261021] 클릭 사운드를 주문 카드에서 재생하도록 옮겨 중복 재생 방지
* @date 2026-10-21
*/

/*
* [261020] ListView 증분 갱신 대신 고정 카드의 모델·Visibility·클릭을 동기화
* @date 2026-10-20
*/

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
#include "Metropia/UI/Cooking/OrderInteractionController.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "ItemSubsystem/Inv_ItemSubsystemTypes.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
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

	if (UCookingMainWidget* MainWidget = GetMainWidget())
	{
		for (int32 CustomerNumber = 1; CustomerNumber <= 3; ++CustomerNumber)
		{
			if (UMetropiaOrderEntryWidget* EntryWidget = MainWidget->GetOrderWidget(CustomerNumber))
			{
				EntryWidget->OnFixedOrderClicked.RemoveAll(this);
			}
		}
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

	// 카드는 자기 자리에서 퇴장한 뒤 Hidden이 되며 다른 주문은 이동하지 않는다.
	OrderItems.Remove(Order);
	RefreshOrders();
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
	OrderEntry->Customer = Customer;
	OrderEntry->CustomerNumber = IsValid(Table) ? Table->GetCustomerNumber() : 0;
	OrderEntry->StressValue = 1.0f;
	OrderEntry->Image_Food = GetItemIcon(Order.ItemActor);
	OrderEntry->FoodName = GetItemName(this, Order.ItemActor);
	OrderEntry->Model_Ingredients.Reset();

	// 고정 카드에 전달하기 전에 재료 모델을 채운다.
	for (const TSubclassOf<AMetropiaItemActor>& IngredientClass : Order.Ingredients)
	{
		UIngredientEntryObject* IngredientEntry = NewObject<UIngredientEntryObject>(OrderEntry);
		IngredientEntry->Image_Ingredient = GetItemIcon(IngredientClass);
		const AMetropiaItemActor* IngredientDefaultObject = IngredientClass.GetDefaultObject();
		if (IsValid(IngredientDefaultObject) && IsValid(IngredientDefaultObject->GetItemComponent()))
		{
			const FGameplayTag ItemType = IngredientDefaultObject->GetItemComponent()->GetItemManifest().GetItemType();
			if (ItemType.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ingredients.Vegetable"), false)))
			{
				IngredientEntry->IngredientType = EMeropiaCookingIngredientType::Vegetable;
			}
			else if (ItemType.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ingredients.Meat"), false)))
			{
				IngredientEntry->IngredientType = EMeropiaCookingIngredientType::Meat;
			}
			else if (ItemType.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ingredients.Ectoplasm"), false)))
			{
				IngredientEntry->IngredientType = EMeropiaCookingIngredientType::Ectoplasm;
			}
		}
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
		if (IsValid(Entry))
		{
			// 고정 카드가 퇴장할 때 이 값으로 Exit_Success·Exit_Fail을 고른다.
			Entry->bServeSucceeded = IsValid(Customer) && Customer->IsServeSucceeded();
		}
		RemoveOrder(Entry);
	}
}

void UCookingOrderWidgetController::HandleOrderClicked(UOrderEntryObject* OrderEntry)
{
	if (!IsValid(OrderEntry))
	{
		return;
	}

	// 퇴장 중인 항목은 이미 맵에서 제거되므로 서빙 대상으로 다시 선택되지 않는다.
	const TWeakObjectPtr<AMetropiaCookingCustomerCharacter>* Customer =
		CustomerOrders.FindKey(TWeakObjectPtr<UOrderEntryObject>(OrderEntry));
	AMeropiaCookingPlayerController* PlayerController = Cast<AMeropiaCookingPlayerController>(GetOwner());
	if (Customer && Customer->IsValid() && IsValid(PlayerController))
	{
		if (UOrderInteractionController* Interaction = UOrderInteractionController::GetForPlayer(PlayerController))
		{
			Interaction->RequestServe(Customer->Get());
		}
	}
}

void UCookingOrderWidgetController::UpdateOrderStressValues()
{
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

	UCookingMainWidget* MainWidget = GetMainWidget();
	if (IsValid(MainWidget)
		&& IsValid(MainWidget->GetOrderWidget(1))
		&& IsValid(MainWidget->GetOrderWidget(2))
		&& IsValid(MainWidget->GetOrderWidget(3)))
	{
		for (int32 CustomerNumber = 1; CustomerNumber <= 3; ++CustomerNumber)
		{
			UMetropiaOrderEntryWidget* EntryWidget = MainWidget->GetOrderWidget(CustomerNumber);
			if (!EntryWidget->OnFixedOrderClicked.IsBoundToObject(this))
			{
				EntryWidget->OnFixedOrderClicked.AddUObject(this, &ThisClass::HandleOrderClicked);
			}

			UOrderEntryObject* SlotOrder = nullptr;
			for (const TObjectPtr<UOrderEntryObject>& Order : OrderItems)
			{
				if (Order->CustomerNumber == CustomerNumber)
				{
					SlotOrder = Order.Get();
					break;
				}
			}
			EntryWidget->SetFixedOrder(SlotOrder);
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

UCookingMainWidget* UCookingOrderWidgetController::GetMainWidget() const
{
	const APlayerController* OwningPlayer = Cast<APlayerController>(GetOwner());
	const AMetropiaHUD* HUD = IsValid(OwningPlayer) ? Cast<AMetropiaHUD>(OwningPlayer->GetHUD()) : nullptr;
	UCookingMainWidget* MainWidget = IsValid(HUD) ? Cast<UCookingMainWidget>(HUD->WidgetOverlay) : nullptr;
	return MainWidget;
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
