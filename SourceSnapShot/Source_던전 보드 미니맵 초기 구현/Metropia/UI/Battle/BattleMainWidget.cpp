/**
 * @class : 위젯 블루프린트로 만들어 관리하기 위한 UBattleMainWidget 클래스입니다
 * @authors : 이창진
*/


#include "BattleMainWidget.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Player/Inv_PlayerControllerComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "HAL/PlatformProcess.h"
#include "Widgets/HUD/Inv_HUDWidget.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Widgets/Loot/Inv_LootWindow.h"

/**
	 *	@namespace : 이 위젯을 소유한 로컬 플레이어 Pawn의 ASC를 찾습니다
	 *	@details :
	 *				1. UI는 AttributeSet을 직접 들고 있지 않으므로 PlayerController -> Pawn -> ASC 순서로 찾아갑니다
	 *				2. GAS 표준 방식에 맞추기 위해 UAbilitySystemBlueprintLibrary를 사용합니다
*/

namespace MetropiaOverlayMain
{
	static UAbilitySystemComponent* GetOwningAbilitySystemComponent(const UBattleMainWidget* Widget)
	{
		if (!Widget)
		{
			return nullptr;
		}

		const APlayerController* PlayerController = Widget->GetOwningPlayer();
		AActor* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Pawn);
	}
}

void UBattleMainWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(WBP_InventorySpatial))
	{
		WBP_InventorySpatial->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (IsValid(WBP_InventoryLoot))
	{
		WBP_InventoryLoot->SetVisibility(ESlateVisibility::Collapsed);
	}

	AMetropiaPlayerController* MetropiaPlayerController = Cast<AMetropiaPlayerController>(GetOwningPlayer());
	if (!IsValid(MetropiaPlayerController))
	{
		return;
	}

	UInv_PlayerControllerComponent* InventoryPlayerControllerComponent = MetropiaPlayerController->GetInventoryControllerComponent();
	UInv_InventoryComponent* PlayerInventoryComponent = MetropiaPlayerController->GetPlayerInventoryComponent();

	if (IsValid(InventoryPlayerControllerComponent))
	{
		InventoryPlayerControllerComponent->SetHUDWidget(WBP_InventoryHUDWidget);
		InventoryPlayerControllerComponent->SetLootMenu(WBP_InventoryLoot);
	}

	if (IsValid(PlayerInventoryComponent))
	{
		PlayerInventoryComponent->SetInventoryMenu(WBP_InventorySpatial);
	}
}

/**
 *	@brief : 로컬 플레이어의 현재 Health 값을 UI에서 읽기 위한 함수입니다
 *	@details : Health는 AttributeSet에 복제되어 있으므로 UI는 ASC를 통해 현재 값을 조회합니다
 */
float UBattleMainWidget::GetLocalPlayerHealth() const
{
	if (const UAbilitySystemComponent* ASC = MetropiaOverlayMain::GetOwningAbilitySystemComponent(this))
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetHealthAttribute());
	}

	return 0.f;
}

/**
 *	@brief : 로컬 플레이어의 MaxHealth 값을 UI에서 읽기 위한 함수입니다
 *	@details : 체력바 비율 계산에 필요한 최대 체력 값을 ASC에서 조회합니다
 */
float UBattleMainWidget::GetLocalPlayerMaxHealth() const
{
	if (const UAbilitySystemComponent* ASC = MetropiaOverlayMain::GetOwningAbilitySystemComponent(this))
	{
		return ASC->GetNumericAttribute(UMetropiaAttributeSet::GetMaxHealthAttribute());
	}

	return 0.f;
}

/**
 *	@brief : 체력바 ProgressBar에 넣을 0~1 사이의 체력 비율을 반환합니다
 *	@details : MaxHealth가 0인 예외 상황을 막고, 결과 값을 Clamp해서 UI Percent 범위 안에 맞춥니다
 */
float UBattleMainWidget::GetLocalPlayerHealthPercent() const
{
	const float MaxHealth = GetLocalPlayerMaxHealth();
	if (MaxHealth <= 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(GetLocalPlayerHealth() / MaxHealth, 0.f, 1.f);
}
