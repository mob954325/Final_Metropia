/*
* [260922] CookingMoneyWidgetController 컴포넌트 추가
* [260922] CookingTimerWidgetController 컴포넌트 추가
* @date 2026-09-22
* [260923] 주문 목록 프레젠터 컴포넌트 생성
* @date 2026-09-23
* [261006] 상호작용 위젯 컨트롤러 컴포넌트 생성
* @date 2026-10-06
*/

#include "MeropiaCookingPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "TimerManager.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Player/Inv_InventoryControllerComponent.h"
#include "Metropia/Input/MetropiaInputConfig.h"
#include "Metropia/Input/MetropiaEnhancedInputComponent.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Components/UI/Common/MetropiaOptionWidgetController.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionWidgetController.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/UI/Cooking/MeropiaCookingIngredientSelectionWidget.h"
#include "Metropia/Components/UI/Cooking/Income/CookingIncomeWidgetController.h"
#include "Metropia/Components/UI/Cooking/Timer/CookingTimerWidgetController.h"
#include "Metropia/Components/UI/Cooking/Order/CookingOrderWidgetController.h"

AMeropiaCookingPlayerController::AMeropiaCookingPlayerController()
{
	PlayerInventoryComponent = CreateDefaultSubobject<UInv_InventoryComponent>("PlayerInventoryComponent");
	InventoryControllerComponent = CreateDefaultSubobject<UInv_InventoryControllerComponent>("InventoryControllerComponent");
	CookingMoneyController = CreateDefaultSubobject<UCookingIncomeWidgetController>("CookingMoneyController");
	CookingTimerController = CreateDefaultSubobject<UCookingTimerWidgetController>("CookingTimerController");
	CookingOrderController = CreateDefaultSubobject<UCookingOrderWidgetController>("CookingOrderComponent");
	SystemWidgetController = CreateDefaultSubobject<UMetropiaSystemWidgetController>("SystemWidgetController");
	OptionWidgetController = CreateDefaultSubobject<UMetropiaOptionWidgetController>("OptionWidgetController");
	InteractionWidgetControllerComponent = CreateDefaultSubobject<UMetropiaInteractionWidgetController>("InteractionWidgetControllerComponent");
}

void AMeropiaCookingPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	bShowMouseCursor = true;
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	if (HasAuthority() && IsValid(PlayerInventoryComponent))
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &ThisClass::ImportIngredientStockFromInventory);
	}
}

bool AMeropiaCookingPlayerController::RequestServeCustomer(AMetropiaCookingCustomerCharacter* Customer)
{
	AMeropiaCookingLevelCharacter* PlayerCharacter = GetPawn<AMeropiaCookingLevelCharacter>();
	if (!IsValid(Customer) || !IsValid(PlayerCharacter))
	{
		return false;
	}

	if (HasAuthority())
	{
		return Customer->TryServeHeldFood(PlayerCharacter);
	}

	ServerServeCustomer(Customer);
	return true;
}

void AMeropiaCookingPlayerController::ServerServeCustomer_Implementation(AMetropiaCookingCustomerCharacter* Customer)
{
	if (IsValid(Customer))
	{
		if (AMeropiaCookingLevelCharacter* PlayerCharacter = GetPawn<AMeropiaCookingLevelCharacter>())
		{
			Customer->TryServeHeldFood(PlayerCharacter);
		}
	}
}

void AMeropiaCookingPlayerController::ImportIngredientStockFromInventory()
{
	if (!HasAuthority() || !IsValid(PlayerInventoryComponent))
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UMeropiaCookingIngredientStockSubsystem* StockSubsystem = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>() : nullptr;
	if (!IsValid(StockSubsystem))
	{
		return;
	}

	// 실패한 전투의 복원 아이템은 재고에 더하지 않고 모두 폐기한다.
	// 실패해도 아이템은 보존되어야한다 (261006 : 이성호)
	/*if (!StockSubsystem->bLastBattleSucceeded)
	{
		const TArray<UInv_InventoryItem*> Items = PlayerInventoryComponent->GetAllItems();
		for (UInv_InventoryItem* Item : Items)
		{
			PlayerInventoryComponent->RemoveItem(Item);
		}
		return;
	 }*/

	const FGameplayTag VegetableTag = FGameplayTag::RequestGameplayTag(
		FName(TEXT("GameItems.Ingredients.Vegetable")), false);
	const FGameplayTag MeatTag = FGameplayTag::RequestGameplayTag(
		FName(TEXT("GameItems.Ingredients.Meat")), false);
	const FGameplayTag EctoplasmTag = FGameplayTag::RequestGameplayTag(
		FName(TEXT("GameItems.Ingredients.Ectoplasm")), false);
	if (!VegetableTag.IsValid() || !MeatTag.IsValid() || !EctoplasmTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooking ingredient tags are missing; inventory import was skipped."));
		return;
	}

	int32 VegetableCount = 0;
	int32 MeatCount = 0;
	int32 EctoplasmCount = 0;
	const TArray<UInv_InventoryItem*> Items = PlayerInventoryComponent->GetAllItems();
	for (const UInv_InventoryItem* Item : Items)
	{
		if (!IsValid(Item))
		{
			continue;
		}

		const FGameplayTag ItemType = Item->GetItemManifest().GetItemType();
		if (ItemType.IsValid())
		{
			UE_LOG(LogTemp, Warning, TEXT("ItemType: %s"), *ItemType.ToString());
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("ItemType is Invalid"));
		}
		
		const int32 Count = Item->IsStackable() ? FMath::Max(0, Item->GetTotalStackCount()) : 1;
		if (ItemType.MatchesTagExact(VegetableTag))
		{
			VegetableCount = static_cast<int32>(FMath::Min(
				static_cast<int64>(VegetableCount) + Count, static_cast<int64>(MAX_int32)));
		}
		else if (ItemType.MatchesTagExact(MeatTag))
		{
			MeatCount = static_cast<int32>(FMath::Min(
				static_cast<int64>(MeatCount) + Count, static_cast<int64>(MAX_int32)));
		}
		else if (ItemType.MatchesTagExact(EctoplasmTag))
		{
			EctoplasmCount = static_cast<int32>(FMath::Min(
				static_cast<int64>(EctoplasmCount) + Count, static_cast<int64>(MAX_int32)));
		}
	}

	StockSubsystem->AddStock(EMeropiaCookingIngredientType::Vegetable, VegetableCount);
	StockSubsystem->AddStock(EMeropiaCookingIngredientType::Meat, MeatCount);
	StockSubsystem->AddStock(EMeropiaCookingIngredientType::Ectoplasm, EctoplasmCount);
	for (UInv_InventoryItem* Item : Items)
	{
		PlayerInventoryComponent->RemoveItem(Item);
	}
}

void AMeropiaCookingPlayerController::OpenCookingIngredientSelection(
	AActor* CookingStation,
	const FGameplayTag AcceptedIngredientTag,
	const FText& Title)
{
	if (!IsValid(CookingStation)
		|| !AcceptedIngredientTag.IsValid()
		|| !IsValid(PlayerInventoryComponent)
		|| !IngredientSelectionWidgetClass)
	{
		return;
	}

	if (!IsValid(IngredientSelectionWidget))
	{
		IngredientSelectionWidget = CreateWidget<UMeropiaCookingIngredientSelectionWidget>(this, IngredientSelectionWidgetClass);
		if (!IsValid(IngredientSelectionWidget))
		{
			return;
		}

		IngredientSelectionWidget->OnIngredientSelected.AddUniqueDynamic(this, &ThisClass::HandleCookingIngredientSelected); 
		IngredientSelectionWidget->AddToViewport();
	}

	ActiveCookingStation = CookingStation;
	ActiveAcceptedIngredientTag = AcceptedIngredientTag;
	IngredientSelectionWidget->SetupSelection(PlayerInventoryComponent, AcceptedIngredientTag, Title);
	IngredientSelectionWidget->SetVisibility(ESlateVisibility::Visible);

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(IngredientSelectionWidget->TakeWidget());
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

bool AMeropiaCookingPlayerController::IsCookingIngredientSelectionOpen() const
{
	return IsValid(IngredientSelectionWidget) && IngredientSelectionWidget->IsVisible();
}

void AMeropiaCookingPlayerController::CloseCookingIngredientSelection()
{
	if (IsValid(IngredientSelectionWidget))
	{
		IngredientSelectionWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	ActiveCookingStation = nullptr;
	ActiveAcceptedIngredientTag = FGameplayTag::EmptyTag;
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

bool AMeropiaCookingPlayerController::TryDeliverItemToCookingStation(AActor* CookingStation, AActor* ItemActor) const
{
	if (!IsValid(CookingStation)
		|| !IsValid(ItemActor)
		|| !CookingStation->Implements<UMeropiaCookingItemReceiverInterface>())
	{
		return false;
	}

	if (void* NativeAddress = CookingStation->GetNativeInterfaceAddress(UMeropiaCookingItemReceiverInterface::StaticClass()))
	{
		return static_cast<IMeropiaCookingItemReceiverInterface*>(NativeAddress)->TryReceiveItem_Implementation(ItemActor);
	}

	return IMeropiaCookingItemReceiverInterface::Execute_TryReceiveItem(CookingStation, ItemActor);
}

void AMeropiaCookingPlayerController::HandleCookingIngredientSelected(UInv_InventoryItem* SelectedItem)
{
	if (!IsValid(PlayerInventoryComponent)
		|| !IsValid(ActiveCookingStation)
		|| !IsValid(SelectedItem)
		|| !PlayerInventoryComponent->ContainsItem(SelectedItem)
		|| SelectedItem->GetTotalStackCount() <= 0)
	{
		if (IsValid(IngredientSelectionWidget))
		{
			IngredientSelectionWidget->RebuildEntries();
		}
		return;
	}

	const FInv_ItemManifest& SourceManifest = SelectedItem->GetItemManifest();
	if (!SourceManifest.GetItemType().MatchesTag(ActiveAcceptedIngredientTag))
	{
		if (IsValid(IngredientSelectionWidget))
		{
			IngredientSelectionWidget->RebuildEntries();
		}
		return;
	}

	FInv_ItemManifest SpawnManifest = SourceManifest;
	if (FInv_StackableFragment* StackableFragment = SpawnManifest.GetFragmentOfTypeMutable<FInv_StackableFragment>())
	{
		StackableFragment->SetStackCount(1);
	}

	AActor* SpawnedItem = SpawnManifest.SpawnPickupActor(this, ActiveCookingStation->GetActorLocation(), ActiveCookingStation->GetActorRotation());
	if (!IsValid(SpawnedItem))
	{
		return;
	}

	if (!TryDeliverItemToCookingStation(ActiveCookingStation, SpawnedItem))
	{
		SpawnedItem->Destroy();
		return;
	}

	PlayerInventoryComponent->Server_ConsumeItem(SelectedItem);
	CloseCookingIngredientSelection();
}

void AMeropiaCookingPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsValid(CookingInputContext))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(CookingInputContext, 0);
		}
	}

	if (UMetropiaEnhancedInputComponent* MetropiaEnhancedInputComponent = Cast<UMetropiaEnhancedInputComponent>(InputComponent))
	{
		if (IsValid(MoveAction))
		{
			MetropiaEnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMeropiaCookingPlayerController::Move);
		}

		if (IsValid(CookingInputConfig))
		{
			MetropiaEnhancedInputComponent->BindInputActions(CookingInputConfig, this, &ThisClass::InputTagPressed, &ThisClass::InputTagReleased, &ThisClass::InputTagHeld);
		}
	}
}

UMetropiaAbilitySystemComponent* AMeropiaCookingPlayerController::GetPawnAbilitySystemComponent() const
{
	IAbilitySystemInterface* AbilitySystemInterface = Cast<IAbilitySystemInterface>(GetPawn());
	if (!AbilitySystemInterface)
	{
		return nullptr;
	}

	return Cast<UMetropiaAbilitySystemComponent>(AbilitySystemInterface->GetAbilitySystemComponent());
}

// 스폰 방향과 무관하게 실제 카메라의 수평 방향을 기준으로 이동한다.
void AMeropiaCookingPlayerController::Move(const FInputActionValue& InputActionValue)
{
	// 전투 컨트롤러와 같은 이동 잠금. 전투 쪽은 UMetropiaAbilityInputComponent를 거치지만
	// 그 컴포넌트의 HasMatchingGameplayTag()도 결국 폰 ASC로 위임하므로 직접 조회해도 동등하다.
	const UMetropiaAbilitySystemComponent* AbilitySystemComponent = GetPawnAbilitySystemComponent();
	if (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().Player_InputPressed))
	{
		return;
	}

	const FVector2D InputAxisVector = InputActionValue.Get<FVector2D>();
	FVector ViewLocation;
	FRotator Rotation;
	GetPlayerViewPoint(ViewLocation, Rotation);
	const FRotator YawRotation(0.0f, Rotation.Yaw, 0.0f);
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	if (APawn* ControlledPawn = GetPawn<APawn>())
	{
		ControlledPawn->AddMovementInput(ForwardDirection, InputAxisVector.Y);
		ControlledPawn->AddMovementInput(RightDirection, InputAxisVector.X);
	}
}

void AMeropiaCookingPlayerController::InputTagPressed(FGameplayTag InputTag)
{
	if (SystemWidgetController && SystemWidgetController->InputTagPressed(InputTag))
	{
		return;
	}
	
	if (UMetropiaAbilitySystemComponent* AbilitySystemComponent = GetPawnAbilitySystemComponent())
	{
		AbilitySystemComponent->InputTagPressed(InputTag);
	}
}

void AMeropiaCookingPlayerController::InputTagReleased(FGameplayTag InputTag)
{
	if (UMetropiaAbilitySystemComponent* AbilitySystemComponent = GetPawnAbilitySystemComponent())
	{
		AbilitySystemComponent->InputTagReleased(InputTag);
	}
}

void AMeropiaCookingPlayerController::InputTagHeld(FGameplayTag InputTag)
{
	// 던지기는 누른 순간 한 번만 실행하고 도마의 연속 입력은 유지한다.
	if (InputTag.MatchesTagExact(FMetropiaGameplayTags::Get().InputTag_Cooking_Throw))
	{
		return;
	}
	if (UMetropiaAbilitySystemComponent* AbilitySystemComponent = GetPawnAbilitySystemComponent())
	{
		AbilitySystemComponent->InputTagHeld(InputTag);
	}
}
