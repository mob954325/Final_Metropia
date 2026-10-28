/*
* [261021] 손님 몸체와 주문 위젯의 호버 입력을 공통 원본으로 처리
* @date 2026-10-21
*/

/*
* [261021] 완성 요리 소지 시에만 주문 호버 연출과 입력 사운드 허용
* @date 2026-10-21
*/

/*
* [261021] 손님별 호버 입력 합산과 공통 UI 사운드 및 기존 서빙 요청 연결
* @date 2026-10-21
*/

#include "OrderInteractionController.h"

#include "Blueprint/UserWidget.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/UI/Cooking/CustomerOrderWidget.h"
#include "Metropia/UI/Cooking/MainOverlay/Order/MetropiaOrderEntryWidget.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"

UOrderInteractionController* UOrderInteractionController::GetForPlayer(APlayerController* PlayerController)
{
	AMetropiaHUD* HUD = IsValid(PlayerController) ? Cast<AMetropiaHUD>(PlayerController->GetHUD()) : nullptr;
	return IsValid(HUD) ? HUD->GetOrderInteractionController() : nullptr;
}

UWorld* UOrderInteractionController::GetWorld() const
{
	const AMetropiaHUD* HUD = GetTypedOuter<AMetropiaHUD>();
	return IsValid(HUD) ? HUD->GetWorld() : nullptr;
}

APlayerController* UOrderInteractionController::GetPlayerController() const
{
	const AMetropiaHUD* HUD = GetTypedOuter<AMetropiaHUD>();
	return IsValid(HUD) ? HUD->GetOwningPlayerController() : nullptr;
}

void UOrderInteractionController::PruneSources()
{
	for (auto It = Sources.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || !It.Value().Customer.IsValid())
		{
			ApplyHovered(It.Key().Get(), false);
			It.RemoveCurrent();
		}
	}
}

void UOrderInteractionController::RegisterSource(UObject* View, AMetropiaCookingCustomerCharacter* Customer)
{
	if (!IsValid(View) || !IsValid(Customer))
	{
		UnregisterSource(View);
		return;
	}
	PruneSources();
	const FOrderInteractionSourceState* Existing = Sources.Find(View);
	if (Existing && Existing->Customer.Get() == Customer)
	{
		RefreshCustomer(Customer);
		return;
	}
	UnregisterSource(View);
	FOrderInteractionSourceState State;
	State.Customer = Customer;
	Sources.Add(View, State);
	RefreshCustomer(Customer);
}

void UOrderInteractionController::UnregisterSource(UObject* View)
{
	if (const FOrderInteractionSourceState* State = Sources.Find(View))
	{
		const TWeakObjectPtr<AMetropiaCookingCustomerCharacter> Customer = State->Customer;
		Sources.Remove(View);
		ApplyHovered(View, false);
		RefreshCustomer(Customer.Get());
	}
}

bool UOrderInteractionController::IsCustomerHovered(AMetropiaCookingCustomerCharacter* Customer) const
{
	for (const auto& Pair : Sources)
	{
		if (Pair.Key.IsValid() && Pair.Value.Customer.Get() == Customer && Pair.Value.bHovered)
		{
			return true;
		}
	}
	return false;
}

void UOrderInteractionController::SetSourceHovered(UObject* View, bool bHovered)
{
	PruneSources();
	FOrderInteractionSourceState* State = Sources.Find(View);
	if (!State || State->bHovered == bHovered)
	{
		return;
	}
	AMetropiaCookingCustomerCharacter* Customer = State->Customer.Get();
	const bool bWasHovered = IsCustomerHovered(Customer);
	State->bHovered = bHovered;
	// 동기화된 다른 위젯은 입력 이벤트를 다시 보내지 않으며 사운드도 중복 재생하지 않는다.
	if (bHovered && !bWasHovered && HasHeldFood())
	{
		UMetropiaSoundFunctionLibrary::PlayUISound(GetPlayerController(), MetropiaCookingSoundIds::UI_Hover);
	}
	RefreshCustomer(Customer);
}

void UOrderInteractionController::RefreshCustomer(AMetropiaCookingCustomerCharacter* Customer)
{
	if (!IsValid(Customer))
	{
		return;
	}
	// 마우스 진입 상태는 유지하되, 요리를 내려놓으면 다음 갱신에서 양쪽 연출을 해제한다.
	const bool bHovered = HasHeldFood() && IsCustomerHovered(Customer);
	for (const auto& Pair : Sources)
	{
		if (Pair.Value.Customer.Get() == Customer)
		{
			ApplyHovered(Pair.Key.Get(), bHovered);
		}
	}
}

void UOrderInteractionController::ApplyHovered(UObject* View, bool bHovered)
{
	if (UMetropiaOrderEntryWidget* Entry = Cast<UMetropiaOrderEntryWidget>(View))
	{
		Entry->ApplyOrderHovered(bHovered);
	}
	else if (UCustomerOrderWidget* Icon = Cast<UCustomerOrderWidget>(View))
	{
		Icon->ApplyOrderHovered(bHovered);
	}
	else if (AMetropiaCookingCustomerCharacter* Body = Cast<AMetropiaCookingCustomerCharacter>(View))
	{
		Body->ApplyOrderHovered(bHovered);
	}
}

void UOrderInteractionController::PlaySelectSound(UObject* View)
{
	if (Sources.Contains(View) && HasHeldFood())
	{
		UMetropiaSoundFunctionLibrary::PlayUISound(GetPlayerController(), MetropiaCookingSoundIds::UI_Select);
	}
}

bool UOrderInteractionController::HasHeldFood() const
{
	const APlayerController* PlayerController = GetPlayerController();
	const AMeropiaCookingLevelCharacter* Character = IsValid(PlayerController)
		? PlayerController->GetPawn<AMeropiaCookingLevelCharacter>() : nullptr;
	const UMeropiaCookingHeldItemComponent* Held = IsValid(Character) ? Character->GetHeldItemComponent() : nullptr;
	if (!IsValid(Held))
	{
		return false;
	}
	const FGameplayTag FoodRootTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Foods"), false);
	for (const AMeropiaCookingItemActor* Item : Held->GetHeldAllItem())
	{
		if (IsValid(Item) && IsValid(Item->GetItemComponent()) && FoodRootTag.IsValid()
			&& Item->GetItemComponent()->GetItemManifest().GetItemType().MatchesTag(FoodRootTag))
		{
			return true;
		}
	}
	return false;
}

bool UOrderInteractionController::RequestServe(AMetropiaCookingCustomerCharacter* Customer)
{
	AMeropiaCookingPlayerController* PlayerController = Cast<AMeropiaCookingPlayerController>(GetPlayerController());
	return IsValid(PlayerController) && IsValid(Customer) && HasHeldFood()
		&& PlayerController->RequestServeCustomer(Customer);
}

void UOrderInteractionController::Reset()
{
	for (const auto& Pair : Sources)
	{
		ApplyHovered(Pair.Key.Get(), false);
	}
	Sources.Reset();
}
