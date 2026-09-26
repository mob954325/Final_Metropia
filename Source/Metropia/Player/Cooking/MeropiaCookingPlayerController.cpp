/*
* [260922] CookingMoneyWidgetController 컴포넌트 추가
* [260922] CookingTimerWidgetController 컴포넌트 추가
* @date 2026-09-22
* [260923] 주문 목록 프레젠터 컴포넌트 생성
* @date 2026-09-23
*/

#include "MeropiaCookingPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Player/Inv_InventoryControllerComponent.h"
#include "Metropia/Input/MetropiaInputConfig.h"
#include "Metropia/Input/MetropiaEnhancedInputComponent.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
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
}

void AMeropiaCookingPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	bShowMouseCursor = true;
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
	SetInputMode(FInputModeGameOnly());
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

// 기본 움직임 함수. 방향 계산은 AMetropiaPlayerController::Move와 동일하게 유지한다.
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
	const FRotator Rotation = GetControlRotation();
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
	if (UMetropiaAbilitySystemComponent* AbilitySystemComponent = GetPawnAbilitySystemComponent())
	{
		AbilitySystemComponent->InputTagHeld(InputTag);
	}
}
