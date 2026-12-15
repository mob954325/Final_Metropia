/*
* [261120] 진행 대기 문구 하드코딩 한국어를 NSLOCTEXT로 변경(다국어 지원)
* @date 2026-11-20
*/
/*
* [261002] 인벤토리 수류탄 갯수를 TextBlock_SpecialAttackCount에 표시하는 RefreshSpecialAttackCount 추가
* @date 2026-10-02
*/
/**
 * @class : 위젯 블루프린트로 만들어 관리하기 위한 UBattleMainWidget 클래스입니다
 * @authors : 이창진
*/


#include "BattleMainWidget.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/AbilitySystem/Ability/MetropiaGrenadeAbility.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Player/Inv_InventoryControllerComponent.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/Widget.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Components/CanvasPanel.h"
#include "Blueprint/WidgetTree.h"
#include "HAL/PlatformProcess.h"
#include "Inventory/MetropiaInventorySpatialWidget.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/UI/Battle/MetropiaBulletBar.h"
#include "Metropia/UI/Battle/Weapon/MetropiaWeaponHUDFeedbackWidget.h"
#include "Metropia/UI/Battle/Loot/MetropiaLootNotificationListWidget.h"
#include "Metropia/UI/Character/MetropiaCappedHealthBar.h"
#include "Metropia/UI/Character/MetropiaCharacterStaminaBar.h"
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
	InitializeLootNotificationList();

	InitializePlayerHealthBar();
	InitializePlayerStaminaBar();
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
	InitializeSyringeCount(PlayerInventoryComponent);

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

UMetropiaLootNotificationListWidget* UBattleMainWidget::GetLootNotificationListWidget() const
{
	return IsValid(WBP_LootNotificationList) ? WBP_LootNotificationList.Get() : LootNotificationListWidget.Get();
}

void UBattleMainWidget::InitializeLootNotificationList()
{
	if (!IsValid(WidgetTree) || IsValid(WBP_LootNotificationList) || IsValid(LootNotificationListWidget))
	{
		return;
	}

	UWidget* ExistingRoot = WidgetTree->RootWidget;
	UOverlay* HudOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	HudOverlay->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = HudOverlay;
	if (IsValid(ExistingRoot))
	{
		if (UOverlaySlot* RootSlot = HudOverlay->AddChildToOverlay(ExistingRoot))
		{
			RootSlot->SetHorizontalAlignment(HAlign_Fill);
			RootSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}

	UClass* ListClass = LoadClass<UMetropiaLootNotificationListWidget>(nullptr,
		TEXT("/Game/Blueprints/UI/Battle/Overlay/WBP_LootNotificationList.WBP_LootNotificationList_C"));
	LootNotificationListWidget = CreateWidget<UMetropiaLootNotificationListWidget>(
		GetOwningPlayer(), ListClass ? ListClass : UMetropiaLootNotificationListWidget::StaticClass());
	if (IsValid(LootNotificationListWidget))
	{
		if (UOverlaySlot* ListSlot = HudOverlay->AddChildToOverlay(LootNotificationListWidget))
		{
			ListSlot->SetHorizontalAlignment(ListClass ? HAlign_Fill : HAlign_Left);
			ListSlot->SetVerticalAlignment(ListClass ? VAlign_Fill : VAlign_Center);
			if (!ListClass)
			{
				ListSlot->SetPadding(FMargin(28.f, 0.f, 0.f, 0.f));
			}
		}
	}
}

void UBattleMainWidget::NativeDestruct()
{
	if (IsValid(WeaponFeedbackWidget)) WeaponFeedbackWidget->RestoreTargets();
	UnbindWeaponIconDelegates();
	UnbindSyringeCountDelegates();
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

FText UBattleMainWidget::FormatProcessShowText(const FText& ProcessLabel)
{
	return FText::Format(NSLOCTEXT("BattleMainWidget", "ProcessReady", "{0} 준비 중..."), ProcessLabel);
}

FText UBattleMainWidget::FormatProcessUpdateText(const FText& ProcessLabel, int32 RemainingSeconds)
{
	if (RemainingSeconds > 0)
	{
		return FText::Format(NSLOCTEXT("BattleMainWidget", "ProcessRunning", "{0} 중... {1}초"), ProcessLabel, FText::AsNumber(RemainingSeconds));
	}

	return FText::Format(NSLOCTEXT("BattleMainWidget", "ProcessDone", "{0} 완료"), ProcessLabel);
}

void UBattleMainWidget::ShowProcessWaiting(const FText& ProcessLabel)
{
	RaiseProcessWaitingZOrder();

	CachedProcessLabel = ProcessLabel;

	if (IsValid(Process_CanvasPanel))
	{
		Process_CanvasPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (IsValid(ProgressBar_ProcessWaiting))
	{
		ProgressBar_ProcessWaiting->SetPercent(0.0f);
		ProgressBar_ProcessWaiting->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (IsValid(TextBlock_ProcessContent))
	{
		TextBlock_ProcessContent->SetText(FormatProcessShowText(CachedProcessLabel));
		TextBlock_ProcessContent->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}

void UBattleMainWidget::UpdateProcessWaiting(float Percent, int32 RemainingSeconds)
{
	RaiseProcessWaitingZOrder();

	if (IsValid(Process_CanvasPanel))
	{
		Process_CanvasPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (IsValid(ProgressBar_ProcessWaiting))
	{
		ProgressBar_ProcessWaiting->SetPercent(FMath::Clamp(Percent, 0.0f, 1.0f));
	}

	if (!IsValid(TextBlock_ProcessContent))
	{
		return;
	}

	TextBlock_ProcessContent->SetText(FormatProcessUpdateText(CachedProcessLabel, RemainingSeconds));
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

	if (IsValid(Process_CanvasPanel))
	{
		Process_CanvasPanel->SetVisibility(ESlateVisibility::Collapsed);
	}

	CachedProcessLabel = FText::GetEmpty();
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

	RaiseWidget(Process_CanvasPanel, ProcessWaitingZOrder);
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

void UBattleMainWidget::InitializePlayerStaminaBar()
{
	if (!IsValid(WBP_PlayerStaminaBar))
	{
		return;
	}

	WBP_PlayerStaminaBar->SetOwnerCharacter(Cast<ACharacter>(GetOwningPlayerPawn()));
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
	if (IsValid(Image_WeaponIcon) && !bCapturedDefaultWeaponIcon)
	{
		DefaultWeaponIconBrush = Image_WeaponIcon->GetBrush();
		bCapturedDefaultWeaponIcon = true;
	}

	UnbindWeaponIconDelegates();
	WeaponIconInventoryComponent = PlayerInventoryComponent;

	if (IsValid(PlayerInventoryComponent))
	{
		PlayerInventoryComponent->OnItemChanged.AddUniqueDynamic(this, &ThisClass::HandleWeaponAmmoChanged);
		PlayerInventoryComponent->OnSwitchedToBaseWeapon.AddUniqueDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
		PlayerInventoryComponent->OnWeaponFired.AddUniqueDynamic(this, &ThisClass::HandleWeaponFired);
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
	InventoryComponent->OnItemChanged.RemoveDynamic(this, &ThisClass::HandleWeaponAmmoChanged);
	InventoryComponent->OnSwitchedToBaseWeapon.RemoveDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
	InventoryComponent->OnWeaponFired.RemoveDynamic(this, &ThisClass::HandleWeaponFired);
	InventoryComponent->OnItemUnequipped.RemoveDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
	WeaponIconInventoryComponent.Reset();
}

void UBattleMainWidget::RefreshWeaponIcon()
{
	RefreshWeaponFeedback();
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

void UBattleMainWidget::NativeConstruct()
{
	Super::NativeConstruct();
	InitializeWeaponFeedback();
	const auto* Controller = Cast<AMetropiaPlayerController>(GetOwningPlayer());
	InitializeWeaponIcon(IsValid(Controller) ? Controller->GetPlayerInventoryComponent() : nullptr);
}

void UBattleMainWidget::InitializeWeaponFeedback()
{
	if (!IsValid(WeaponFeedbackWidget) && IsValid(WidgetTree))
	{
		// Existing Blueprint slot: no reparenting or layout/size changes.
		UCanvasPanel* WeaponSlot = Cast<UCanvasPanel>(WidgetTree->FindWidget(TEXT("WeaponSlot_CanvasPanel")));
		if (IsValid(WeaponSlot))
		{
			WeaponFeedbackWidget = CreateWidget<UMetropiaWeaponHUDFeedbackWidget>(this);
			if (UCanvasPanelSlot* EffectSlot = WeaponSlot->AddChildToCanvas(WeaponFeedbackWidget))
			{
				EffectSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
				EffectSlot->SetOffsets(FMargin(0.f));
				EffectSlot->SetZOrder(1);
			}
		}
	}
	if (IsValid(WeaponFeedbackWidget))
	{
		WeaponFeedbackWidget->SetTargets(Image_WeaponIcon, IsValid(WBP_BulletBar) ? WBP_BulletBar->TextBlock_Bullet.Get() : nullptr);
		WeaponFeedbackWidget->Configure(WeaponHUDFeedbackSettings);
	}
}

void UBattleMainWidget::SetWeaponHUDFeedbackSettings(const FMetropiaWeaponHUDFeedbackSettings& InSettings)
{
	WeaponHUDFeedbackSettings = InSettings;
	if (IsValid(WeaponFeedbackWidget)) WeaponFeedbackWidget->Configure(WeaponHUDFeedbackSettings);
	RefreshWeaponFeedback();
}

void UBattleMainWidget::RefreshWeaponFeedback()
{
	if (IsValid(WBP_BulletBar)) WBP_BulletBar->RefreshBulletBar();
	if (!IsValid(WeaponFeedbackWidget)) return;
	const UInv_InventoryComponent* Inventory = WeaponIconInventoryComponent.Get();
	const UInv_InventoryItem* Weapon = IsValid(Inventory) ? Inventory->GetEquippedRangedWeapon() : nullptr;
	const bool BaseWeapon = IsValid(Inventory) && Inventory->IsBaseWeaponItem(Weapon);
	const bool Infinite = IsValid(Inventory) && Inventory->IsEquippedWeaponReserveInfinite();
	const int64 Loaded = IsValid(Inventory) ? Inventory->GetEquippedWeaponLoadedAmmoCount() : 0;
	const int64 Reserve = IsValid(Inventory) ? Inventory->GetEquippedWeaponReserveAmmoCount() : 0;
	WeaponFeedbackWidget->ObserveWeapon(Weapon, BaseWeapon, static_cast<int32>(FMath::Clamp<int64>(Loaded + Reserve, 0, MAX_int32)), Infinite);
}

void UBattleMainWidget::HandleWeaponAmmoChanged(UInv_InventoryItem* Item)
{
	RefreshWeaponFeedback();
}

void UBattleMainWidget::HandleWeaponFired(UInv_InventoryItem* Item)
{
	if (IsValid(WeaponFeedbackWidget)) WeaponFeedbackWidget->NotifyShot(Item);
}

/**
 *	@brief : 인벤토리의 주사기(체력 포션) 갯수 표시를 초기화하고 변경 델리게이트에 바인딩합니다
 *	@details : 매 틱 갱신 대신 아이템 추가/제거/변경 이벤트에만 반응합니다. standalone에서는 소모 시 스택 감소도 OnItemChanged로 통지됩니다
 */
void UBattleMainWidget::InitializeSyringeCount(UInv_InventoryComponent* PlayerInventoryComponent)
{
	UnbindSyringeCountDelegates();
	SyringeInventoryComponent = PlayerInventoryComponent;

	if (IsValid(PlayerInventoryComponent))
	{
		if (!PlayerInventoryComponent->OnItemAdded.IsAlreadyBound(this, &ThisClass::HandleSyringeInventoryChanged))
		{
			PlayerInventoryComponent->OnItemAdded.AddDynamic(this, &ThisClass::HandleSyringeInventoryChanged);
		}

		if (!PlayerInventoryComponent->OnItemRemoved.IsAlreadyBound(this, &ThisClass::HandleSyringeInventoryChanged))
		{
			PlayerInventoryComponent->OnItemRemoved.AddDynamic(this, &ThisClass::HandleSyringeInventoryChanged);
		}

		if (!PlayerInventoryComponent->OnItemChanged.IsAlreadyBound(this, &ThisClass::HandleSyringeInventoryChanged))
		{
			PlayerInventoryComponent->OnItemChanged.AddDynamic(this, &ThisClass::HandleSyringeInventoryChanged);
		}
	}

	RefreshSyringeCount();
	RefreshSpecialAttackCount();
}

void UBattleMainWidget::UnbindSyringeCountDelegates()
{
	UInv_InventoryComponent* InventoryComponent = SyringeInventoryComponent.Get();
	if (!IsValid(InventoryComponent))
	{
		SyringeInventoryComponent.Reset();
		return;
	}

	InventoryComponent->OnItemAdded.RemoveDynamic(this, &ThisClass::HandleSyringeInventoryChanged);
	InventoryComponent->OnItemRemoved.RemoveDynamic(this, &ThisClass::HandleSyringeInventoryChanged);
	InventoryComponent->OnItemChanged.RemoveDynamic(this, &ThisClass::HandleSyringeInventoryChanged);
	SyringeInventoryComponent.Reset();
}

/**
 *	@brief : 인벤토리를 훑어 주사기(체력 포션) 갯수를 세어 TextBlock에 표시합니다
 *	@details : 하드코딩한 ItemType 대신 FInv_HealthPotionFragment 보유 여부로 주사기를 식별하고, 스택 아이템은 스택 수를 합산합니다
 */
void UBattleMainWidget::RefreshSyringeCount()
{
	if (!IsValid(TextBlock_HealItemCount))
	{
		return;
	}

	int32 SyringeCount = 0;
	if (const UInv_InventoryComponent* InventoryComponent = SyringeInventoryComponent.Get())
	{
		for (const UInv_InventoryItem* Item : InventoryComponent->GetAllItems())
		{
			if (!IsValid(Item) || !Item->GetItemManifest().GetFragmentOfType<FInv_HealthPotionFragment>())
			{
				continue;
			}

			SyringeCount += Item->IsStackable() ? FMath::Max(0, Item->GetTotalStackCount()) : 1;
		}
	}

	TextBlock_HealItemCount->SetText(FText::AsNumber(SyringeCount));
}

/**
 *	@brief : 인벤토리의 수류탄(BP_Grenade) 갯수를 세어 TextBlock_SpecialAttackCount에 표시합니다
 *	@details : Q 수류탄 어빌리티가 소모하는 TAG_GameItems_Consumables_Grenade 타입 기준이며, 스택 아이템은 스택 수를 합산합니다
 */
void UBattleMainWidget::RefreshSpecialAttackCount()
{
	if (!IsValid(TextBlock_SpecialAttackCount))
	{
		return;
	}

	int32 GrenadeCount = 0;
	if (const UInv_InventoryComponent* InventoryComponent = SyringeInventoryComponent.Get())
	{
		GrenadeCount = InventoryComponent->CountItemsByType(TAG_GameItems_Consumables_Grenade);
	}

	TextBlock_SpecialAttackCount->SetText(FText::AsNumber(GrenadeCount));
}

// 주사기·수류탄이 같은 인벤토리 델리게이트를 공유하므로 변경 시 둘 다 갱신한다
void UBattleMainWidget::HandleSyringeInventoryChanged(UInv_InventoryItem* Item)
{
	RefreshSyringeCount();
	RefreshSpecialAttackCount();
}
