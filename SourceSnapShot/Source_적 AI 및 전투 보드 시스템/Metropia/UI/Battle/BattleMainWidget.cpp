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
#include "Player/Inv_InventoryControllerComponent.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/ProgressBar.h"
#include "Components/Widget.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "HAL/PlatformProcess.h"
#include "Inventory/MetropiaInventorySpatialWidget.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/UI/Battle/MetropiaBulletBar.h"
#include "Metropia/UI/Character/MetropiaCharacterHealthBar.h"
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

	InitializePlayerHealthBar();
	HideProcessWaiting();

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

	UInv_InventoryControllerComponent* InventoryPlayerControllerComponent = MetropiaPlayerController->GetInventoryControllerComponent();
	UInv_InventoryComponent* PlayerInventoryComponent = MetropiaPlayerController->GetPlayerInventoryComponent();

	InitializeBulletBar(PlayerInventoryComponent);
	InitializeWeaponIcon(PlayerInventoryComponent);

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

void UBattleMainWidget::NativeDestruct()
{
	UnbindWeaponIconDelegates();
	Super::NativeDestruct();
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

void UBattleMainWidget::ShowProcessWaiting()
{
	RaiseProcessWaitingZOrder();

	if (IsValid(Overlay_ProcessWaiting))
	{
		Overlay_ProcessWaiting->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (IsValid(ProgressBar_ProcessWaiting))
	{
		ProgressBar_ProcessWaiting->SetPercent(0.0f);
		ProgressBar_ProcessWaiting->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (IsValid(TextBlock_ProcessContent))
	{
		TextBlock_ProcessContent->SetText(FText::FromString(TEXT("제작 준비 중...")));
		TextBlock_ProcessContent->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}

void UBattleMainWidget::UpdateProcessWaiting(float Percent, int32 RemainingSeconds)
{
	RaiseProcessWaitingZOrder();

	if (IsValid(Overlay_ProcessWaiting))
	{
		Overlay_ProcessWaiting->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (IsValid(ProgressBar_ProcessWaiting))
	{
		ProgressBar_ProcessWaiting->SetPercent(FMath::Clamp(Percent, 0.0f, 1.0f));
	}

	if (!IsValid(TextBlock_ProcessContent))
	{
		return;
	}

	if (RemainingSeconds > 0)
	{
		TextBlock_ProcessContent->SetText(
			FText::Format(FText::FromString(TEXT("{0}초전...")), FText::AsNumber(RemainingSeconds))
		);
	}
	else
	{
		TextBlock_ProcessContent->SetText(FText::FromString(TEXT("완료")));
	}
}

void UBattleMainWidget::HideProcessWaiting()
{
	if (IsValid(ProgressBar_ProcessWaiting))
	{
		ProgressBar_ProcessWaiting->SetPercent(0.0f);
		ProgressBar_ProcessWaiting->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (IsValid(TextBlock_ProcessContent))
	{
		TextBlock_ProcessContent->SetText(FText::GetEmpty());
		TextBlock_ProcessContent->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (IsValid(Overlay_ProcessWaiting))
	{
		Overlay_ProcessWaiting->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UBattleMainWidget::SetText_TextBlock_Map(const FText& Text)
{
	if (IsValid(TextBlock_Map))
	{
		TextBlock_Map->SetText(Text);
	}
}

void UBattleMainWidget::SetImage_Image_MapIcon(UTexture2D* Texture2D)
{
	if (IsValid(Image_MapIcon) && IsValid(Texture2D))
	{
		Image_MapIcon->SetBrushFromTexture(Texture2D, true);
	}
}

void UBattleMainWidget::RaiseProcessWaitingZOrder()
{
	constexpr int32 ProcessWaitingZOrder = 1000;

	auto RaiseWidget = [](UWidget* Widget, int32 ZOrder)
	{
		if (!IsValid(Widget))
		{
			return;
		}

		if (UCanvasPanelSlot* CanvasPanelSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
		{
			CanvasPanelSlot->SetZOrder(ZOrder);
		}
	};

	RaiseWidget(Overlay_ProcessWaiting, ProcessWaitingZOrder);
	RaiseWidget(ProgressBar_ProcessWaiting, ProcessWaitingZOrder);
	RaiseWidget(TextBlock_ProcessContent, ProcessWaitingZOrder + 1);
}

void UBattleMainWidget::InitializePlayerHealthBar()
{
	if (!IsValid(WBP_PlayerHealthBar))
	{
		return;
	}

	WBP_PlayerHealthBar->SetOwnerCharacter(Cast<ACharacter>(GetOwningPlayerPawn()));
}

void UBattleMainWidget::InitializeBulletBar(UInv_InventoryComponent* PlayerInventoryComponent)
{
	if (!IsValid(WBP_BulletBar))
	{
		return;
	}

	WBP_BulletBar->SetInventoryComponent(PlayerInventoryComponent);
}

void UBattleMainWidget::InitializeWeaponIcon(UInv_InventoryComponent* PlayerInventoryComponent)
{
	if (IsValid(Image_WeaponIcon))
	{
		DefaultWeaponIconBrush = Image_WeaponIcon->GetBrush();
	}

	UnbindWeaponIconDelegates();
	WeaponIconInventoryComponent = PlayerInventoryComponent;

	if (IsValid(PlayerInventoryComponent))
	{
		if (!PlayerInventoryComponent->OnItemEquipped.IsAlreadyBound(this, &ThisClass::HandleInventoryEquipmentChanged))
		{
			PlayerInventoryComponent->OnItemEquipped.AddDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
		}

		if (!PlayerInventoryComponent->OnItemUnequipped.IsAlreadyBound(this, &ThisClass::HandleInventoryEquipmentChanged))
		{
			PlayerInventoryComponent->OnItemUnequipped.AddDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
		}
	}

	RefreshWeaponIcon();
}

void UBattleMainWidget::UnbindWeaponIconDelegates()
{
	UInv_InventoryComponent* InventoryComponent = WeaponIconInventoryComponent.Get();
	if (!IsValid(InventoryComponent))
	{
		WeaponIconInventoryComponent.Reset();
		return;
	}

	InventoryComponent->OnItemEquipped.RemoveDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
	InventoryComponent->OnItemUnequipped.RemoveDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
	WeaponIconInventoryComponent.Reset();
}

void UBattleMainWidget::RefreshWeaponIcon()
{
	if (!IsValid(Image_WeaponIcon))
	{
		return;
	}

	const UInv_InventoryComponent* InventoryComponent = WeaponIconInventoryComponent.Get();
	const FGameplayTag WeaponItemType = FGameplayTag::RequestGameplayTag(FName(TEXT("GameItems.Equipment.Weapons")), false);
	if (IsValid(InventoryComponent) && WeaponItemType.IsValid())
	{
		for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
		{
			if (!IsValid(EquippedItem) || !EquippedItem->GetItemManifest().GetItemType().MatchesTag(WeaponItemType))
			{
				continue;
			}

			const FInv_ImageFragment* ImageFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_ImageFragment>();
			if (ImageFragment && IsValid(ImageFragment->GetIcon()))
			{
				Image_WeaponIcon->SetBrushFromTexture(ImageFragment->GetIcon());
				return;
			}
		}
	}

	Image_WeaponIcon->SetBrush(DefaultWeaponIconBrush);
}

void UBattleMainWidget::HandleInventoryEquipmentChanged(UInv_InventoryItem* Item)
{
	RefreshWeaponIcon();
}
