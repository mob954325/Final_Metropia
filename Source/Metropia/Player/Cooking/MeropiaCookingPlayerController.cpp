/*
* [261104] 재료 지정을 아이템 액터 BP 참조(ItemType 태그 정확 비교)로 변경, 맵이 비면 변환 건너뜀
* @date 2026-11-04
* [261021] 손님 몸체 마우스 호버·클릭 이벤트 활성화
* @date 2026-10-21
*/

/*
* [260922] CookingMoneyWidgetController 컴포넌트 추가
* [260922] CookingTimerWidgetController 컴포넌트 추가
* @date 2026-09-22
* [260923] 주문 목록 프레젠터 컴포넌트 생성
* @date 2026-09-23
* [261006] 상호작용 위젯 컨트롤러 컴포넌트 생성
* @date 2026-10-06
* [261013] 장사 라운드 중 A/D 레인 이동(정차 지점 자동 이동) 추가
* @date 2026-10-13
*/

#include "MeropiaCookingPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "TimerManager.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Player/Inv_InventoryControllerComponent.h"
#include "Metropia/Input/MetropiaInputConfig.h"
#include "Metropia/Input/MetropiaEnhancedInputComponent.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Components/UI/Common/MetropiaOptionWidgetController.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionWidgetController.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/UI/Cooking/MeropiaCookingIngredientSelectionWidget.h"
#include "Metropia/Components/UI/Cooking/Income/CookingIncomeWidgetController.h"
#include "Metropia/Components/UI/Cooking/Timer/CookingTimerWidgetController.h"
#include "Metropia/Components/UI/Cooking/Order/CookingOrderWidgetController.h"

namespace
{
// 재료 아이템 액터 BP 맵을 인벤토리 아이템의 ItemType 태그로 바로 찾을 수 있는 조회 테이블로 푼다.
// 키 BP의 CDO에 있는 ItemComponent 매니페스트 ItemType을 쓰며, 태그 비교는 정확 일치(FGameplayTag 동등 비교)다.
TMap<FGameplayTag, EMeropiaCookingIngredientType> BuildIngredientTypeByItemType(
	const TMap<TSubclassOf<AMetropiaItemActor>, EMeropiaCookingIngredientType>& IngredientByItemActor)
{
	TMap<FGameplayTag, EMeropiaCookingIngredientType> IngredientByItemType;
	for (const TPair<TSubclassOf<AMetropiaItemActor>, EMeropiaCookingIngredientType>& Pair : IngredientByItemActor)
	{
		if (!IsValid(Pair.Key) || Pair.Value == EMeropiaCookingIngredientType::None)
		{
			continue;
		}

		const AMetropiaItemActor* DefaultItem = Pair.Key.GetDefaultObject();
		const UInv_ItemComponent* ItemComponent = IsValid(DefaultItem) ? DefaultItem->GetItemComponent() : nullptr;
		if (!IsValid(ItemComponent))
		{
			UE_LOG(LogTemp, Warning, TEXT("Cooking ingredient %s has no ItemComponent; it was skipped."), *GetNameSafe(Pair.Key));
			continue;
		}

		const FGameplayTag ItemType = ItemComponent->GetItemManifest().GetItemType();
		if (!ItemType.IsValid())
		{
			UE_LOG(LogTemp, Warning, TEXT("Cooking ingredient %s has no ItemType; it was skipped."), *GetNameSafe(Pair.Key));
			continue;
		}

		if (const EMeropiaCookingIngredientType* Existing = IngredientByItemType.Find(ItemType))
		{
			if (*Existing != Pair.Value)
			{
				UE_LOG(LogTemp, Warning, TEXT("Cooking ingredient %s shares ItemType %s with another entry of a different type; it was skipped."),
					*GetNameSafe(Pair.Key), *ItemType.ToString());
			}
			continue;
		}

		IngredientByItemType.Add(ItemType, Pair.Value);
	}
	return IngredientByItemType;
}
}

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
	// 손님 몸체의 커서 호버·클릭 이벤트(AActor::NotifyActorOnClicked 등)를 받는다.
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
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

	// 재료 BP가 하나도 지정되지 않았다면 아이템을 지우지 않고 변환 전체를 건너뛴다.
	// 그대로 진행하면 재고는 늘지 않은 채 인벤토리만 비워진다.
	const TMap<FGameplayTag, EMeropiaCookingIngredientType> IngredientByItemType =
		BuildIngredientTypeByItemType(IngredientByItemActor);
	if (IngredientByItemType.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooking ingredient blueprints are not set; inventory import was skipped."));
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

	const FGameplayTag CoinTag = FGameplayTag::RequestGameplayTag(
		FName(TEXT("GameItems.Craftables.coin")), false);
	if (!CoinTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooking conversion tags are missing; inventory import was skipped."));
		return;
	}

	int32 VegetableCount = 0;
	int32 MeatCount = 0;
	int32 EctoplasmCount = 0;
	int32 CoinCount = 0;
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
		auto AccumulateCount = [Count](int32& Total)
		{
			Total = static_cast<int32>(FMath::Min(
				static_cast<int64>(Total) + Count, static_cast<int64>(MAX_int32)));
		};

		// 재료 BP 맵에서 푼 테이블을 ItemType 태그로 정확히 조회한다.
		const EMeropiaCookingIngredientType* Ingredient = IngredientByItemType.Find(ItemType);
		switch (Ingredient ? *Ingredient : EMeropiaCookingIngredientType::None)
		{
		case EMeropiaCookingIngredientType::Vegetable:
			AccumulateCount(VegetableCount);
			break;
		case EMeropiaCookingIngredientType::Meat:
			AccumulateCount(MeatCount);
			break;
		case EMeropiaCookingIngredientType::Ectoplasm:
			AccumulateCount(EctoplasmCount);
			break;
		default:
			if (ItemType.MatchesTagExact(CoinTag))
			{
				AccumulateCount(CoinCount);
			}
			break;
		}
	}

	if (CoinCount > 0)
	{
		AMeropiaCookingGameMode* GameMode = GetWorld()->GetAuthGameMode<AMeropiaCookingGameMode>();
		if (!IsValid(GameMode) || !IsValid(GameMode->GetProgressSubsystem()))
		{
			// 지급할 수 없으면 재고와 인벤토리를 유지해 재호출 시 안전하게 전환한다.
			UE_LOG(LogTemp, Warning, TEXT("Cooking money is unavailable; inventory import was skipped."));
			return;
		}

		const int64 ConvertedMoney = static_cast<int64>(CoinCount) * FMath::Max(0, MoneyPerCoin);
		const int64 NewMoney = static_cast<int64>(GameMode->GetMoney()) + ConvertedMoney;
		GameMode->SetMoney(static_cast<int32>(FMath::Min(NewMoney, static_cast<int64>(MAX_int32))));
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

// 카메라 시점의 수평 방향을 기준으로 이동한다. 캐릭터가 이동 방향으로 회전해도 기준 축은 변하지 않는다. ( 261013 )
// 장사 중 A/D 레인 이동도 같은 기준을 쓴다.
FRotator AMeropiaCookingPlayerController::GetMoveBasisRotation() const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	GetPlayerViewPoint(ViewLocation, ViewRotation);
	return FRotator(0.0f, ViewRotation.Yaw, 0.0f);
}

void AMeropiaCookingPlayerController::Move(const FInputActionValue& InputActionValue)
{
	// 도마에서 썰기 중 등 캐릭터 이동이 잠긴 동안에는 일반 이동과 레인 이동 입력을 모두 무시한다. ( 261016 )
	const AMeropiaCookingLevelCharacter* ControlledCharacter = GetPawn<AMeropiaCookingLevelCharacter>();
	if (IsValid(ControlledCharacter) && ControlledCharacter->IsMovementLocked())
	{
		return;
	}

	// 전투 컨트롤러와 같은 이동 잠금. 전투 쪽은 UMetropiaAbilityInputComponent를 거치지만
	// 그 컴포넌트의 HasMatchingGameplayTag()도 결국 폰 ASC로 위임하므로 직접 조회해도 동등하다.
	const UMetropiaAbilitySystemComponent* AbilitySystemComponent = GetPawnAbilitySystemComponent();
	if (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().Player_InputPressed))
	{
		return;
	}

	FVector2D InputAxisVector = InputActionValue.Get<FVector2D>();
	if (bInvertHorizontalMove)
	{
		InputAxisVector.X = -InputAxisVector.X;
	}
	if (bInvertVerticalMove)
	{
		InputAxisVector.Y = -InputAxisVector.Y;
	}

	// 장사 라운드 중에는 A/D만 정차 지점 간 자동 이동으로 처리하고 W/S는 무시한다. ( 261013 )
	if (bLaneMoveActive)
	{
		HandleLaneMoveInput(InputAxisVector);
		return;
	}

	// [261013] 카메라 기준 이동
	const FRotator YawRotation = GetMoveBasisRotation();

	// const FRotator YawRotation(0.0f, GetControlRotation().Yaw, 0.0f); // [261013] 스폰 방향 기준 회전 코드
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	if (APawn* ControlledPawn = GetPawn<APawn>())
	{
		ControlledPawn->AddMovementInput(ForwardDirection, InputAxisVector.Y);
		ControlledPawn->AddMovementInput(RightDirection, InputAxisVector.X);
	}
}

void AMeropiaCookingPlayerController::PlayerTick(float DeltaTime)
{
	// 입력 처리(Move)는 Super 안에서 일어나므로 그 전에 플래그를 내리고, 후에 입력이 없었으면 뗀 것으로 본다.
	bLaneInputThisFrame = false;
	Super::PlayerTick(DeltaTime);

	if (!bLaneMoveActive)
	{
		return;
	}

	if (!bLaneInputThisFrame)
	{
		LaneHeldSign = 0;
	}
	TickLaneMove(DeltaTime);
}

void AMeropiaCookingPlayerController::BeginLaneMove(const TArray<ATargetPoint*>& Stops)
{
	TArray<ATargetPoint*> SortedStops;
	for (ATargetPoint* Stop : Stops)
	{
		if (IsValid(Stop))
		{
			SortedStops.Add(Stop);
		}
	}

	if (SortedStops.IsEmpty())
	{
		ResetLaneMoveState();
		return;
	}

	SortLaneStopsLeftToRight(SortedStops, GetMoveBasisRotation());

	ResetLaneMoveState();
	for (ATargetPoint* Stop : SortedStops)
	{
		LaneStops.Add(Stop);
	}
	bLaneMoveActive = true;
}

void AMeropiaCookingPlayerController::EndLaneMove()
{
	ResetLaneMoveState();
}

void AMeropiaCookingPlayerController::ApplyLaneWalkSpeed()
{
	const ACharacter* ControlledCharacter = GetPawn<ACharacter>();
	UCharacterMovementComponent* Movement = IsValid(ControlledCharacter) ? ControlledCharacter->GetCharacterMovement() : nullptr;
	if (!IsValid(Movement) || LaneSpeedMovement.Get() == Movement)
	{
		return;
	}

	// 폰이 바뀌었다면 이전 무브먼트를 먼저 되돌린다.
	RestoreLaneWalkSpeed();
	LaneSavedWalkSpeed = Movement->MaxWalkSpeed;
	Movement->MaxWalkSpeed = LaneSavedWalkSpeed * LaneWalkSpeedMultiplier;
	LaneSpeedMovement = Movement;
}

void AMeropiaCookingPlayerController::RestoreLaneWalkSpeed()
{
	if (UCharacterMovementComponent* Movement = LaneSpeedMovement.Get())
	{
		Movement->MaxWalkSpeed = LaneSavedWalkSpeed;
	}
	LaneSpeedMovement.Reset();
}

void AMeropiaCookingPlayerController::ResetLaneMoveState()
{
	RestoreLaneWalkSpeed();
	LaneStops.Reset();
	bLaneMoveActive = false;
	bLaneMoving = false;
	LaneIndex = INDEX_NONE;
	LaneTargetIndex = INDEX_NONE;
	LaneHeldSign = 0;
	LaneStartDirection = FVector2D::ZeroVector;
	LaneStallTime = 0.f;
	bLaneChainPausing = false;
	LaneChainPauseRemaining = 0.f;
	bLaneFacing = false;
}

void AMeropiaCookingPlayerController::BeginLaneFacing(const APawn* ControlledPawn)
{
	bLaneFacing = false;

	// F키로 열리게 될 대상과 같은 기준으로 고르므로 바라보는 쪽이 곧 상호작용 대상이다.
	const AMeropiaCookingLevelCharacter* CookingCharacter = Cast<AMeropiaCookingLevelCharacter>(ControlledPawn);
	const AActor* Target = IsValid(CookingCharacter) ? CookingCharacter->FindClosestWorldInteractable() : nullptr;
	if (!IsValid(Target))
	{
		return;
	}

	const FVector2D ToTarget(Target->GetActorLocation() - CookingCharacter->GetActorLocation());
	if (ToTarget.IsNearlyZero())
	{
		return;
	}

	LaneFacingYaw = FMath::RadiansToDegrees(FMath::Atan2(ToTarget.Y, ToTarget.X));
	bLaneFacing = true;
}

void AMeropiaCookingPlayerController::TickLaneFacing(const float DeltaTime)
{
	APawn* ControlledPawn = GetPawn<APawn>();
	if (!IsValid(ControlledPawn))
	{
		bLaneFacing = false;
		return;
	}

	const FRotator CurrentRotation = ControlledPawn->GetActorRotation();
	const float NewYaw = LaneFaceInterpSpeed > 0.f
		? FMath::FixedTurn(CurrentRotation.Yaw, LaneFacingYaw, LaneFaceInterpSpeed * DeltaTime)
		: LaneFacingYaw;
	ControlledPawn->SetActorRotation(FRotator(CurrentRotation.Pitch, NewYaw, CurrentRotation.Roll));

	if (FMath::IsNearlyZero(FRotator::NormalizeAxis(NewYaw - LaneFacingYaw), 0.1f))
	{
		bLaneFacing = false;
	}
}

void AMeropiaCookingPlayerController::SortLaneStopsLeftToRight(TArray<ATargetPoint*>& Stops, const FRotator& BasisRotation)
{
	// Move와 같은 기준(이동 기준 수평 방향의 오른쪽 축)이라 A는 항상 목록의 앞쪽으로 향한다.
	const FVector Right = FRotationMatrix(FRotator(0.0f, BasisRotation.Yaw, 0.0f)).GetUnitAxis(EAxis::Y);
	Stops.StableSort([&Right](const ATargetPoint& A, const ATargetPoint& B)
	{
		return FVector::DotProduct(A.GetActorLocation(), Right) < FVector::DotProduct(B.GetActorLocation(), Right);
	});
}

int32 AMeropiaCookingPlayerController::ResolveLaneTarget(
	const TArray<float>& StopOffsets, const int32 BaseIndex, const float PawnOffset, const int32 Direction, const float Tolerance)
{
	if (StopOffsets.IsEmpty() || Direction == 0)
	{
		return INDEX_NONE;
	}

	if (StopOffsets.IsValidIndex(BaseIndex))
	{
		// 양 끝에서는 더 가지 않고 멈춘다.
		const int32 Target = FMath::Clamp(BaseIndex + Direction, 0, StopOffsets.Num() - 1);
		return Target != BaseIndex ? Target : INDEX_NONE;
	}

	// 어느 정차 지점에도 서 있지 않으면(라운드 시작 직후 등) 누른 방향에서 가장 가까운 지점으로 간다.
	int32 BestIndex = INDEX_NONE;
	float BestDistance = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < StopOffsets.Num(); ++Index)
	{
		const float Ahead = (StopOffsets[Index] - PawnOffset) * Direction;
		if (Ahead > Tolerance && Ahead < BestDistance)
		{
			BestDistance = Ahead;
			BestIndex = Index;
		}
	}
	return BestIndex;
}

void AMeropiaCookingPlayerController::HandleLaneMoveInput(const FVector2D& InputAxisVector)
{
	bLaneInputThisFrame = true;

	constexpr float PressThreshold = 0.3f;
	const int32 Sign = InputAxisVector.X > PressThreshold ? 1 : (InputAxisVector.X < -PressThreshold ? -1 : 0);
	if (Sign == 0)
	{
		LaneHeldSign = 0;
		return;
	}

	// 같은 방향을 계속 누르고 있는 동안에는 새 이동을 시작하지 않는다.
	if (Sign == LaneHeldSign)
	{
		return;
	}
	LaneHeldSign = Sign;

	TryStartLaneMove(Sign);
}

int32 AMeropiaCookingPlayerController::ResolveNextLaneIndex(const int32 Direction) const
{
	const APawn* ControlledPawn = GetPawn();
	if (!IsValid(ControlledPawn))
	{
		return INDEX_NONE;
	}

	const FVector Right = FRotationMatrix(GetMoveBasisRotation()).GetUnitAxis(EAxis::Y);
	TArray<float> StopOffsets;
	for (const TWeakObjectPtr<ATargetPoint>& Stop : LaneStops)
	{
		StopOffsets.Add(Stop.IsValid() ? FVector::DotProduct(Stop->GetActorLocation(), Right) : 0.0f);
	}

	// 걸어가는 중에 한 번 더 누르면 그 지점을 기준으로 다음 칸을 잡는다(반대로 누르면 되돌아간다).
	const int32 BaseIndex = bLaneMoving ? LaneTargetIndex : LaneIndex;
	const int32 TargetIndex = ResolveLaneTarget(StopOffsets, BaseIndex, FVector::DotProduct(ControlledPawn->GetActorLocation(), Right), Direction, LaneArrivalTolerance);
	return LaneStops.IsValidIndex(TargetIndex) && LaneStops[TargetIndex].IsValid() ? TargetIndex : INDEX_NONE;
}

bool AMeropiaCookingPlayerController::TryStartLaneMove(const int32 Direction)
{
	const APawn* ControlledPawn = GetPawn();
	const int32 TargetIndex = ResolveNextLaneIndex(Direction);
	if (!IsValid(ControlledPawn) || TargetIndex == INDEX_NONE)
	{
		return false;
	}

	ApplyLaneWalkSpeed();
	bLaneChainPausing = false; // 대기 중에 새로 눌렀다면 대기를 끝내고 바로 출발한다.
	LaneTargetIndex = TargetIndex;
	bLaneMoving = true;
	bLaneFacing = false; // 새 이동이 시작되면 돌던 회전은 이동 방향 회전(CMC)에 맡긴다.
	LaneStallTime = 0.f;
	LaneStartDirection = FVector2D(LaneStops[TargetIndex]->GetActorLocation() - ControlledPawn->GetActorLocation()).GetSafeNormal();
	return true;
}

void AMeropiaCookingPlayerController::TickLaneMove(const float DeltaTime)
{
	// 라운드 도중 레벨이 바뀌는 등 정차 지점이 사라졌다면 일반 이동으로 되돌린다.
	for (const TWeakObjectPtr<ATargetPoint>& Stop : LaneStops)
	{
		if (!Stop.IsValid())
		{
			ResetLaneMoveState();
			return;
		}
	}

	if (bLaneFacing)
	{
		TickLaneFacing(DeltaTime);
	}

	// 도마에서 썰기 중 등으로 캐릭터 이동이 잠기면 걷던 자동 이동은 이어가지 않고 취소한다. ( 261016 )
	// 걷는 도중이었다면 어느 정차 지점에도 서 있지 않으므로 LaneIndex를 비운다(정차 지점에 서 있던 경우는 유지).
	const AMeropiaCookingLevelCharacter* LockedCharacter = GetPawn<AMeropiaCookingLevelCharacter>();
	if (IsValid(LockedCharacter) && LockedCharacter->IsMovementLocked())
	{
		if (bLaneMoving)
		{
			bLaneMoving = false;
			LaneIndex = INDEX_NONE;
		}
		bLaneChainPausing = false;
		return;
	}

	// 꾹 누르고 지나가다 정차 지점에서 잠깐 멈춰 있는 동안. 이동 입력은 넣지 않고, 도착할 때 시작한 바라보기는 이어서 진행한다.
	if (bLaneChainPausing)
	{
		APawn* PausedPawn = GetPawn<APawn>();
		if (LaneHeldSign == 0 || !IsValid(PausedPawn))
		{
			// 키를 뗐으면 이 지점에서 그대로 멈춘다. 대상 쪽 바라보기는 도착할 때 이미 시작했다.
			bLaneChainPausing = false;
			return;
		}

		// 멈춤 시간이 지나도 대상 쪽으로 도는 중이면 다 돌 때까지 기다렸다가 출발한다.
		LaneChainPauseRemaining -= DeltaTime;
		if (LaneChainPauseRemaining > 0.f || bLaneFacing)
		{
			return;
		}

		bLaneChainPausing = false;
		if (TryStartLaneMove(LaneHeldSign))
		{
			// 이 프레임에도 입력을 넣어 출발이 한 프레임 늦어지지 않게 한다.
			const FVector2D ToNext(LaneStops[LaneTargetIndex]->GetActorLocation() - PausedPawn->GetActorLocation());
			PausedPawn->AddMovementInput(FVector(ToNext.GetSafeNormal(), 0.0), 1.0f);
		}
		else
		{
			BeginLaneFacing(PausedPawn);
		}
		return;
	}

	if (!bLaneMoving)
	{
		return;
	}

	APawn* ControlledPawn = GetPawn<APawn>();
	const ATargetPoint* Stop = LaneStops.IsValidIndex(LaneTargetIndex) ? LaneStops[LaneTargetIndex].Get() : nullptr;
	if (!IsValid(ControlledPawn) || !IsValid(Stop))
	{
		bLaneMoving = false;
		LaneIndex = INDEX_NONE;
		return;
	}

	// 입력으로 이동이 잠기는 동안(F 연타 등)에는 일반 이동과 마찬가지로 자동 이동도 멈춘다.
	const UMetropiaAbilitySystemComponent* AbilitySystemComponent = GetPawnAbilitySystemComponent();
	if (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().Player_InputPressed))
	{
		return;
	}

	const FVector2D ToStop(Stop->GetActorLocation() - ControlledPawn->GetActorLocation());
	const bool bArrived = ToStop.Size() <= LaneArrivalTolerance;
	// 프레임이 길어 목표를 지나쳐도 제자리에서 맴돌지 않도록 진행 방향이 뒤집히면 도착으로 본다.
	const bool bPassed = FVector2D::DotProduct(ToStop, LaneStartDirection) <= 0.0f;
	if (bArrived || bPassed)
	{
		bLaneMoving = false;
		LaneIndex = LaneTargetIndex;

		// 키를 누르고 있고 다음 정차 지점이 있으면 이어서 간다. 맨 끝이면 아래에서 평소처럼 멈추고 바라본다.
		if (bLaneChainWhileHeld && LaneHeldSign != 0 && ResolveNextLaneIndex(LaneHeldSign) != INDEX_NONE)
		{
			if (LaneChainPauseTime > 0.f)
			{
				// 지점마다 대상 쪽을 바라보며 잠깐 멈췄다가 출발한다.
				BeginLaneFacing(ControlledPawn);
				bLaneChainPausing = true;
				LaneChainPauseRemaining = LaneChainPauseTime;
				return;
			}

			// 멈춤 없이 이어간다. 이 프레임에도 입력을 넣어 끊김을 막는다.
			if (TryStartLaneMove(LaneHeldSign))
			{
				const FVector2D ToNext(LaneStops[LaneTargetIndex]->GetActorLocation() - ControlledPawn->GetActorLocation());
				ControlledPawn->AddMovementInput(FVector(ToNext.GetSafeNormal(), 0.0), 1.0f);
				return;
			}
		}

		BeginLaneFacing(ControlledPawn);
		return;
	}

	LaneStallTime = ControlledPawn->GetVelocity().SizeSquared2D() < FMath::Square(10.0f) ? LaneStallTime + DeltaTime : 0.f;
	if (LaneStallTime >= LaneStallTimeout)
	{
		bLaneMoving = false;
		LaneIndex = INDEX_NONE;
		return;
	}

	ControlledPawn->AddMovementInput(FVector(ToStop.GetSafeNormal(), 0.0), 1.0f);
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
