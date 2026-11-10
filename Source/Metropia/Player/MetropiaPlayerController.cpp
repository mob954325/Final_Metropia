/*
* [261106] 결과창 표시 태그가 있으면 크로스헤어 대신 일반 커서 사용
* @date 2026-11-06
* [261105] 마우스 입력 없이 UI 전환 시 커서 재조회, 전투 복귀 시 뷰포트 포커스 복원
* [261105] 크로스헤어 인스턴스를 생성해 Crosshairs 소프트웨어 커서로 등록
* [261105] 던전 전투 중 기본 포인터를 숨기고 UI 조작 시 복원
* @date 2026-11-05
* [261102] 시작 연출 중 입력을 막는 Cinematic 입력 상태와 SetCinematicInputLocked 추가
* [261015] 퀘스트 아이템 보유 수량 집계용 플레이어 인벤토리 등록
* [261008] Nakama 로그인·UID 등록 기능 제거
* [260929] 사망 연출 컴포넌트 생성 타입을 CombatDeathEffectController로 변경
* [260929] 새 Pawn 소유 시 이전 사망 연출의 시간 배율과 카메라 복구
* [260929] 사망 연출 CombatDeathEffectController를 기본 컴포넌트로 등록
* [260928] 인벤토리 컨트롤러 기본 서브오브젝트 이름 원복
* [260928] 인벤토리 컨트롤러 기본 서브오브젝트 이름 변경
* [260928] 블루프린트에서 비어 있는 인벤토리 컨트롤러 참조 복구
* [260629] Nakama 자동 로그인 호출을 SaveGame 기반 게스트 로그인으로 변경
* [260804] 인벤토리 컴포넌트 초기화위치 변경
* [260921] 시스템·전투 위젯 컨트롤러 컴포넌트를 플레이어 컨트롤러에 등록
* [260922] 옵션 위젯 컨트롤러 컴포넌트 등록
*/
// @date 2026-06-29
// @date 2026-09-21
// @date 2026-09-22
// @date 2026-09-28
// @date 2026-10-08
// @date 2026-10-15
// @date 2026-11-02

/**
 * @class : 블루프린트로 만들어 관리하기 위한 플레이어 컨트롤러 클래스입니다
 * @authors : 이창진
*/


#include "MetropiaPlayerController.h"

#include "Metropia/GameInstance/MetropiaGameInstance.h"
#include "Metropia/Player/MetropiaPlayerCameraManager.h"
#include "Metropia/Player/MetropiaPlayerState.h"
#include "EnhancedInputSubsystems.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/DataTable.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "UnrealClient.h"
#include "Widgets/SViewport.h"
#include "GameFramework/GameStateBase.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/UI/Combat/Reload/MetropiaReloadWidgetController.h"
#include "Metropia/Audio/MetropiaNodemapSound.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Metropia/Components/Input/MetropiaAbilityInputComponent.h"
#include "Metropia/Input/MetropiaEnhancedInputComponent.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardInputComponent.h"
#include "Metropia/Components/UI/Combat/MetropiaCombatSystemWidgetController.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/Quest/MetropiaQuestSubsystem.h"
#include "Metropia/Components/Cheat/MetropiaCheatControllerComponent.h"
#include "Metropia/Components/Combat/CombatDeathEffectController.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionWidgetController.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameMode.h"
#include "Metropia/UI/Battle/BattleMainWidget.h"
#include "Metropia/UI/Battle/Crosshair/MetropiaCrosshairWidget.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "UObject/ConstructorHelpers.h"

AMetropiaPlayerController::AMetropiaPlayerController()
{
	static ConstructorHelpers::FClassFinder<UMetropiaCrosshairWidget> CrosshairClass(
		TEXT("/Game/Blueprints/UI/Battle/Crosshair/WBP_BaseCrosshair"));
	BattleCrosshairCursorClass = CrosshairClass.Class;

	// 커서 조준이 카메라 셰이크에 흔들리지 않도록 셰이크 전 시점을 남기는 매니저를 쓴다. ( KAN-944 )
	PlayerCameraManagerClass = AMetropiaPlayerCameraManager::StaticClass();

	// AbilityInput 추가 (20260514 : 이창진)
	AbilityInputComponent = CreateDefaultSubobject<UMetropiaAbilityInputComponent>("AbilityInputComponent");
	// InventoryComponent 추가 (20260514 : 이창진)
	InventoryControllerComponent = CreateDefaultSubobject<UMetropiaInventoryControllerComponent>("MetropiaInventoryControllerComponent");
	PlayerInventoryComponent = CreateDefaultSubobject<UInv_InventoryComponent>("PlayerInventoryComponent");
	// BattleBoardInput 추가 ( 260513 : 이성호 )
	BattleBoardInputComponent = CreateDefaultSubobject<UMetropiaBattleBoardInputComponent>("BattleBoardInputComponent");
	// SystemMenuInput 추가 ( 260922 : 강성근 )
	MetropiaSystemWidgetController = CreateDefaultSubobject<UMetropiaSystemWidgetController>("MetropiaSystemWidgetController");
	// 옵션 위젯 컨트롤러 추가 ( 260922 : 강성근 )
	OptionWidgetControllerComponent = CreateDefaultSubobject<UMetropiaOptionWidgetController>("OptionWidgetControllerComponent");
	// 전투 UI 컨트롤러 추가 ( 260922 : 강성근 )
	CombatSystemWidgetControllerComponent = CreateDefaultSubobject<UMetropiaCombatSystemWidgetController>("CombatSystemWidgetControllerComponent");
	// 전투 사망연출 컨트롤러 추가 ( 260929 : 강성근 )
	CombatDeathEffectController = CreateDefaultSubobject<UCombatDeathEffectController>("CombatDeathEffectController");
	// 디버그 치트 컴포넌트 추가 
	CheatControllerComponent = CreateDefaultSubobject<UMetropiaCheatControllerComponent>("CheatControllerComponent");
	// 장전위젯 컨트롤러 추가
	ReloadWidgetControllerComponent = CreateDefaultSubobject<UMetropiaReloadWidgetController>("ReloadWidgetControllerComponent");
	// 상호작용 위젯 컨트롤러 추가
	InteractionWidgetControllerComponent = CreateDefaultSubobject<UMetropiaInteractionWidgetController>("InteractionWidgetControllerComponent");
}

void AMetropiaPlayerController::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (!IsValid(InventoryControllerComponent))
	{
		InventoryControllerComponent = FindComponentByClass<UMetropiaInventoryControllerComponent>();
	}
	
	// InventoryComponent 초기화
	// @details : 원래는 생성자에서 FObjectFinder로 하드코딩된 경로를 찾았다. 레퍼런스로 바꾸면서 초기화 순서를 변경하였다.
	if (IsValid(ItemCatalog) && IsValid(PlayerInventoryComponent))
	{
		PlayerInventoryComponent->SetItemCatalogDataTable(ItemCatalog);
	}
}

EMouseCursor::Type AMetropiaPlayerController::GetMouseCursor() const
{
	// Default는 인벤토리의 드래그 커서와 일반 화살표가 계속 사용한다.
	return ShouldShowMouseCursor() && IsBattleCrosshairCursorActive()
		? EMouseCursor::Crosshairs : Super::GetMouseCursor();
}

bool AMetropiaPlayerController::IsDungeonWorld() const
{
	// GameMode 인스턴스가 없는 클라이언트에서도 복제된 클래스 정보로 판정한다.
	const AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return IsValid(GameState) && GameState->GameModeClass &&
		GameState->GameModeClass->IsChildOf(AMetropiaDungeonGameMode::StaticClass());
}

void AMetropiaPlayerController::InitializeBattleCrosshairCursor()
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (IsValid(BattleCrosshairCursor) || !IsLocalController() || !IsDungeonWorld() ||
		!BattleCrosshairCursorClass || !LocalPlayer || !LocalPlayer->ViewportClient)
	{
		return;
	}

	BattleCrosshairCursor = CreateWidget<UMetropiaCrosshairWidget>(this, BattleCrosshairCursorClass);
	if (IsValid(BattleCrosshairCursor))
	{
		SetMouseCursorWidget(EMouseCursor::Crosshairs, BattleCrosshairCursor);
	}
}

void AMetropiaPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	// 클라이언트의 GameModeClass 복제가 늦는 경우에도 한 번만 생성한다.
	InitializeBattleCrosshairCursor();
}

void AMetropiaPlayerController::RefreshBattleCursorOnSlateTick(float DeltaTime)
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!IsLocalController() || !IsDungeonWorld() || !LocalPlayer || !LocalPlayer->ViewportClient)
	{
		return;
	}

	FSlateApplication& SlateApplication = FSlateApplication::Get();
	const TSharedPtr<const FSlateUser> SlateUser = LocalPlayer->GetSlateUser();
	const EMouseCursor::Type DesiredCursor = GetMouseCursor();
	if (!SlateUser.IsValid() ||
		(LastQueriedBattleCursor.IsSet() && LastQueriedBattleCursor.GetValue() == DesiredCursor))
	{
		return;
	}

	// 옵션의 UI 전용 포커스가 남으면 뷰포트가 PC 커서 대신 Default를 반환한다.
	UGameViewportClient* ViewportClient = LocalPlayer->ViewportClient;
	if (DesiredCursor == EMouseCursor::Crosshairs && SlateApplication.IsActive() &&
		ViewportClient->Viewport && ViewportClient->Viewport->IsForegroundWindow())
	{
		const TSharedPtr<SViewport> ViewportWidget = ViewportClient->GetGameViewportWidget();
		if (ViewportWidget.IsValid())
		{
			SlateApplication.SetUserFocus(SlateUser->GetUserIndex(), ViewportWidget, EFocusCause::SetDirectly);
		}
	}

	LastQueriedBattleCursor = DesiredCursor;
	// UI 배치가 끝난 Slate 틱에서 새 히트 테스트 경로로 재조회한다. 마우스 이동/클릭은 필요 없다.
	SlateApplication.QueryCursor();
}

void AMetropiaPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnPostTick().Remove(BattleCursorSlateTickHandle);
	}
	BattleCursorSlateTickHandle.Reset();
	LastQueriedBattleCursor.Reset();
	if (IsValid(BattleCrosshairCursor))
	{
		SetMouseCursorWidget(EMouseCursor::Crosshairs, nullptr);
		BattleCrosshairCursor = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

bool AMetropiaPlayerController::IsBattleCrosshairCursorActive() const
{
	if (!IsLocalController() || !IsDungeonWorld() || !IsValid(BattleCrosshairCursor) ||
		InputState != EMetropiaPlayerControllerState::ECombat || bCinematicInputLocked)
	{
		return false;
	}
	if (IsValid(PlayerInventoryComponent) && PlayerInventoryComponent->IsMenuOpen())
	{
		return false;
	}
	// 직접 AddToViewport로 표시되는 성공 결과창도 HUD 스택과 무관하게 처리한다.
	const UAbilitySystemComponent* AbilitySystemComponent =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn());
	if (IsValid(AbilitySystemComponent) &&
		AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_BattleResultOpen))
	{
		return false;
	}

	const AMetropiaHUD* MetropiaHUD = Cast<AMetropiaHUD>(GetHUD());
	const UBattleMainWidget* BattleWidget = IsValid(MetropiaHUD)
		? Cast<UBattleMainWidget>(MetropiaHUD->WidgetOverlay) : nullptr;
	if (!IsValid(BattleWidget) || !BattleWidget->IsInViewport() || !BattleWidget->IsVisible())
	{
		return false;
	}

	const UCommonActivatableWidgetStack* MenuStack = BattleWidget->GetMenuWidgetStack();
	const UCommonActivatableWidgetStack* GameHUDStack = BattleWidget->GetGameHUDWidgetStack();
	return !(IsValid(MenuStack) && MenuStack->GetActiveWidget()) &&
		!(IsValid(GameHUDStack) && GameHUDStack->GetActiveWidget());
}

void AMetropiaPlayerController::BeginPlay()
{
	Super::BeginPlay();
	check(CombatInputContext)
	check(InventoryInputContext)

	if (UEnhancedInputLocalPlayerSubsystem* subSystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		subSystem->AddMappingContext(CombatInputContext, 0);
	}

	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	InitializeBattleCrosshairCursor();

	// 인풋 모드 관련 블루프린트에서 설정하던 내용을 여기서 한다
	FInputModeGameAndUI inputModeData;
	inputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	inputModeData.SetHideCursorDuringCapture(false);
	SetInputMode(inputModeData);

	if (IsLocalController() && FSlateApplication::IsInitialized())
	{
		// 옵션이 게임을 일시정지하면 PlayerTick은 생략되므로 Slate 틱에서 전환을 감지한다.
		BattleCursorSlateTickHandle = FSlateApplication::Get().OnPostTick().AddUObject(
			this, &ThisClass::RefreshBattleCursorOnSlateTick);
	}

	TrySubmitLocalPlayerInfo();
	BindInventoryEquipmentEvents();
	TryEquipInitialWeapon();

	// 던전 플레이어 인벤토리의 보유 수량으로 ITEM_COUNT 퀘스트를 판정한다.
	UMetropiaQuestSubsystem* QuestSubsystem = UMetropiaQuestFunctionLibrary::GetMetropiaQuestSubsystem(this);
	if (IsLocalController() && IsValid(QuestSubsystem))
	{
		QuestSubsystem->SetItemCountInventory(PlayerInventoryComponent);
	}
}

void AMetropiaPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (CombatDeathEffectController)
	{
		CombatDeathEffectController->ResetDeathSlowdown();
	}

	BindInventoryEquipmentEvents();
	RefreshEquippedWeaponVisual();
	TryEquipInitialWeapon();
}

// OnRep은 클라이언트서만 실행해서 리슨서버용으로 따로 만듬
void AMetropiaPlayerController::OnServerReady_Implementation()
{
	AGameStateBase* GS = UGameplayStatics::GetGameState(GetWorld());
	OnLocalPlayerStateReady.Broadcast(PlayerState, GS);
}

void AMetropiaPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	TrySubmitLocalPlayerInfo();
	GameStateReadyBroadcast();
}

void AMetropiaPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UMetropiaEnhancedInputComponent* MetropiaEnhancedInputComponent = CastChecked<UMetropiaEnhancedInputComponent>(InputComponent);
	MetropiaEnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMetropiaPlayerController::Move);
	MetropiaEnhancedInputComponent->BindInputActions(CombatInputConfig, this, &ThisClass::InputTagPressed, &ThisClass::InputTagReleased, &ThisClass::InputTagHeld);
	MetropiaEnhancedInputComponent->BindInputActions(InventoryInputConfig, this, &ThisClass::InputTagPressed, &ThisClass::InputTagReleased, &ThisClass::InputTagHeld);
	MetropiaEnhancedInputComponent->BindInputActions(BattleBoardInputConfig, this, &ThisClass::InputTagPressed, &ThisClass::InputTagReleased, &ThisClass::InputTagHeld);
}

void AMetropiaPlayerController::SetInventoryToggleLocked(const bool& state)
{
	bInventoryToggleLocked = state;
}

bool AMetropiaPlayerController::GetInventoryToggleLocked()
{
	return bInventoryToggleLocked;
}

void AMetropiaPlayerController::SetBattleBoardToggleLocked(const bool& state)
{
	bBattleBoardToggleLocked = state;
}

bool AMetropiaPlayerController::GetBattleBoardToggleLocked()
{
	return bBattleBoardToggleLocked;
}

void AMetropiaPlayerController::ClientPlayNodemapMoveSound_Implementation()
{
	FMetropiaNodemapSound::Play(this, EMetropiaNodemapSoundEvent::Move);
}

void AMetropiaPlayerController::ClientPlaySFX_Implementation(FName SoundId)
{
	UMetropiaSoundFunctionLibrary::PlaySFX(this, SoundId, FVector::ZeroVector);
}

// 기본 움직임 함수
void AMetropiaPlayerController::Move(const FInputActionValue& InputActionValue)
{
	if (bCinematicInputLocked)
		return;

	if (AbilityInputComponent && AbilityInputComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().Player_InputPressed))
		return;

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

void AMetropiaPlayerController::InputTagPressed(FGameplayTag InputTag)
{
	if (MetropiaSystemWidgetController && MetropiaSystemWidgetController->InputTagPressed(InputTag))
	{
		return;
	}

	// 시작 연출 중에는 InputState와 별개로 전투·인벤토리 입력을 모두 막는다.
	if (bCinematicInputLocked)
	{
		return;
	}

	switch (InputState)
	{
	case EMetropiaPlayerControllerState::ECombat:
		if (AbilityInputComponent)
		{
			AbilityInputComponent->InputTagPressed(InputTag);
		}
		break;
	case EMetropiaPlayerControllerState::EInventory:
		if (InventoryControllerComponent)
		{
			InventoryControllerComponent->InputTagPressed(InputTag);
		}
		break;
	case EMetropiaPlayerControllerState::EBoard:
		if (BattleBoardInputComponent)
		{
			BattleBoardInputComponent->InputTagPressed(InputTag);
		}
		break;
	default:
		break;
	}
}

void AMetropiaPlayerController::InputTagReleased(FGameplayTag InputTag)
{
	SetInventoryToggleLocked(false);
	SetBattleBoardToggleLocked(false);
	switch (InputState)
	{
	case EMetropiaPlayerControllerState::ECombat:
		if (AbilityInputComponent)
		{
			AbilityInputComponent->InputTagReleased(InputTag);
		}
		break;
	case EMetropiaPlayerControllerState::EInventory:
		if (InventoryControllerComponent)
		{
			InventoryControllerComponent->InputTagReleased(InputTag);
		}
		break;
	case EMetropiaPlayerControllerState::EBoard:
		if (BattleBoardInputComponent)
		{
			BattleBoardInputComponent->InputTagReleased(InputTag);
		}
		break;
	default:
		break;
	}
}

void AMetropiaPlayerController::InputTagHeld(FGameplayTag InputTag)
{
	if (bCinematicInputLocked)
	{
		return;
	}

	switch (InputState)
	{
	case EMetropiaPlayerControllerState::ECombat:
		if (AbilityInputComponent)
		{
			AbilityInputComponent->InputTagHeld(InputTag);
		}
		break;
	case EMetropiaPlayerControllerState::EInventory:
		if (InventoryControllerComponent)
		{
			InventoryControllerComponent->InputTagHeld(InputTag);
		}
		break;
	case EMetropiaPlayerControllerState::EBoard:
		if (BattleBoardInputComponent)
		{
			BattleBoardInputComponent->InputTagHeld(InputTag);
		}
		break;
	default:
		break;
	}
}

void AMetropiaPlayerController::TrySubmitLocalPlayerInfo()
{
	if (bHasSubmittedLocalPlayerInfo || !IsLocalController() || !PlayerState)
	{
		return;
	}

	const UMetropiaGameInstance* MetropiaGameInstance = Cast<UMetropiaGameInstance>(GetGameInstance());
	if (!MetropiaGameInstance)
	{
		return;
	}

	FString MachineName = MetropiaGameInstance->GetLocalMachineNameText().ToString().TrimStartAndEnd();
	if (MachineName.IsEmpty())
	{
		MachineName = MetropiaGameInstance->GetLocalUserNameText().ToString().TrimStartAndEnd();
	}

	const FString IpAddress = MetropiaGameInstance->GetLocalIpAddressText().ToString();
	if (MachineName.IsEmpty())
	{
		return;
	}

	if (HasAuthority())
	{
		if (AMetropiaPlayerState* MetropiaPlayerState = Cast<AMetropiaPlayerState>(PlayerState))
		{
			MetropiaPlayerState->SetReplicatedPlayerInfo(MachineName, IpAddress);
			bHasSubmittedLocalPlayerInfo = true;
		}
		return;
	}

	ServerSubmitLocalPlayerInfo(MachineName, IpAddress);
	bHasSubmittedLocalPlayerInfo = true;
}

void AMetropiaPlayerController::BindInventoryEquipmentEvents()
{
	if (!IsValid(PlayerInventoryComponent))
	{
		return;
	}

	if (!PlayerInventoryComponent->OnItemEquipped.IsAlreadyBound(this, &ThisClass::HandleInventoryItemEquipped))
	{
		PlayerInventoryComponent->OnItemEquipped.AddDynamic(this, &ThisClass::HandleInventoryItemEquipped);
	}

	if (!PlayerInventoryComponent->OnItemUnequipped.IsAlreadyBound(this, &ThisClass::HandleInventoryItemUnequipped))
	{
		PlayerInventoryComponent->OnItemUnequipped.AddDynamic(this, &ThisClass::HandleInventoryItemUnequipped);
	}
}

void AMetropiaPlayerController::TryEquipInitialWeapon()
{
	if (bHasTriedInitialWeaponEquip || !HasAuthority() || !IsValid(PlayerInventoryComponent) || !IsValid(GetPawn()))
	{
		return;
	}

	for (UInv_InventoryItem* EquippedItem : PlayerInventoryComponent->GetEquippedItems())
	{
		if (IsVisualWeaponItem(EquippedItem))
		{
			bHasTriedInitialWeaponEquip = true;
			RefreshEquippedWeaponVisual();
			return;
		}
	}

	for (UInv_InventoryItem* Item : PlayerInventoryComponent->GetAllItems())
	{
		if (!IsVisualWeaponItem(Item))
		{
			continue;
		}

		bHasTriedInitialWeaponEquip = true;
		PlayerInventoryComponent->Server_EquipSlotClicked(Item, nullptr);
		return;
	}
}

void AMetropiaPlayerController::RefreshEquippedWeaponVisual()
{
	if (!HasAuthority() || !IsValid(PlayerInventoryComponent))
	{
		return;
	}

	AMetropiaCharacter* MetropiaCharacter = GetPawn<AMetropiaCharacter>();
	if (!IsValid(MetropiaCharacter))
	{
		return;
	}

	for (const UInv_InventoryItem* EquippedItem : PlayerInventoryComponent->GetEquippedItems())
	{
		if (!IsValid(EquippedItem))
		{
			continue;
		}

		const FInv_WeaponMeshFragment* WeaponMeshFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponMeshFragment>();
		if (!WeaponMeshFragment || !WeaponMeshFragment->HasValidWeaponMesh())
		{
			continue;
		}

		MetropiaCharacter->SetEquippedWeaponMesh(
			WeaponMeshFragment->GetWeaponMesh(),
			WeaponMeshFragment->GetAttachSocketName());
		return;
	}

	MetropiaCharacter->ClearEquippedWeaponMesh();
}

bool AMetropiaPlayerController::IsVisualWeaponItem(const UInv_InventoryItem* Item) const
{
	if (!IsValid(Item))
	{
		return false;
	}

	const FInv_EquipmentFragment* EquipmentFragment = Item->GetItemManifest().GetFragmentOfType<FInv_EquipmentFragment>();
	const FInv_WeaponMeshFragment* WeaponMeshFragment = Item->GetItemManifest().GetFragmentOfType<FInv_WeaponMeshFragment>();
	return EquipmentFragment && WeaponMeshFragment && WeaponMeshFragment->HasValidWeaponMesh();
}

void AMetropiaPlayerController::HandleInventoryItemEquipped(UInv_InventoryItem* EquippedItem)
{
	RefreshEquippedWeaponVisual();
}

void AMetropiaPlayerController::HandleInventoryItemUnequipped(UInv_InventoryItem* UnequippedItem)
{
	RefreshEquippedWeaponVisual();
}

void AMetropiaPlayerController::GameStateReadyBroadcast()
{
	// PlayerState 준비됐다!!! 방송해라!!
	if (OnLocalPlayerStateReady.IsBound())
	{
		// GS가 바뀔수 있나? 바뀌면 이렇게 해야하고 안바뀌면 미리 캐싱하는게 나을듯
		AGameStateBase* GS = UGameplayStatics::GetGameState(GetWorld());
		OnLocalPlayerStateReady.Broadcast(PlayerState, GS);
	}
}

void AMetropiaPlayerController::ServerSubmitLocalPlayerInfo_Implementation(const FString& InPlayerName, const FString& InIpAddress)
{
	if (AMetropiaPlayerState* MetropiaPlayerState = Cast<AMetropiaPlayerState>(PlayerState))
	{
		MetropiaPlayerState->SetReplicatedPlayerInfo(InPlayerName, InIpAddress);
	}
}

/**
 * @brief InputState를 변경하는 함수
 * @author 이성호
 * @details InputState가 private이여서 만든 setter 함수
 *			창진  2026-06-05		:	값을 대입하는 부분이니 매개변수를 const &로 바꿨습니다.
 */
void AMetropiaPlayerController::ChangePlayerControllerState(const EMetropiaPlayerControllerState& NewState)
{
	// note
	// 만약 InputState가 리플리케이션되야한다면?
	// 해당 함수 Server, Reliable로 변경
	// 그리고 InputState 리플리케이션되게 변경 후 서버쪽 한 번더 갱신하면 될 듯.

	InputState = NewState;
}

/**
 * @brief		IMC를 변경하는 함수
 * @author		이창진
 * @details		IMC 변경을 위해선 이 함수를 호출할 것. 반드시 ChangePlayerControllerState 이전에 호출할 것
 *				이전 State에서 어떤 State로 변경될 것인지를 if ~ else if 문 아래에 추가하면 됩니다. t
 */
void AMetropiaPlayerController::ChangePlayerControllerIMC(const EMetropiaPlayerControllerState& NewState)
{
	UEnhancedInputLocalPlayerSubsystem* subSystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!IsValid(subSystem))
	{
		UE_LOG(LogGameplayTags, Fatal, TEXT("AMetropiaPlayerController::ChangePlayerControllerState(const EMetropiaPlayerControllerState& PrevState, const EMetropiaPlayerControllerState& NewState) 에서 Subsystem을 찾지 못했습니다"));
		return;
	}

	if (InputState == EMetropiaPlayerControllerState::ECombat && NewState == EMetropiaPlayerControllerState::EInventory)
	{
		subSystem->RemoveMappingContext(CombatInputContext);
		subSystem->AddMappingContext(InventoryInputContext, 0);
	}
	else if (InputState == EMetropiaPlayerControllerState::EInventory && NewState == EMetropiaPlayerControllerState::ECombat)
	{
		subSystem->RemoveMappingContext(InventoryInputContext);
		subSystem->AddMappingContext(CombatInputContext, 0);
	}
	else if (InputState == EMetropiaPlayerControllerState::ECombat && NewState == EMetropiaPlayerControllerState::EBoard)
	{
		subSystem->RemoveMappingContext(CombatInputContext);
		subSystem->AddMappingContext(BattleBoardInputContext, 0);
	}
	else if (InputState == EMetropiaPlayerControllerState::EBoard && NewState == EMetropiaPlayerControllerState::ECombat)
	{
		subSystem->RemoveMappingContext(BattleBoardInputContext);
		subSystem->AddMappingContext(CombatInputContext, 0);
	}
	else if (InputState == EMetropiaPlayerControllerState::ECombat && NewState == EMetropiaPlayerControllerState::ECinematic)
	{
		subSystem->RemoveMappingContext(CombatInputContext);
	}
	else if (InputState == EMetropiaPlayerControllerState::ECinematic && NewState == EMetropiaPlayerControllerState::ECombat)
	{
		subSystem->AddMappingContext(CombatInputContext, 0);
	}
}

/**
 * @brief 시작 연출 동안 플레이어 입력을 막거나 되돌린다.
 * @details 전투 매핑 컨텍스트를 빼고 InputState를 Cinematic으로 바꾼다. 이동·시점 무시 플래그도 함께 건다.
 *			전투 상태가 아닐 때(인벤토리 등)는 컨텍스트를 건드리지 않고 무시 플래그만 건다.
 */
void AMetropiaPlayerController::SetCinematicInputLocked(bool bLocked)
{
	if (bCinematicInputLocked == bLocked)
	{
		return;
	}
	bCinematicInputLocked = bLocked;
	UE_LOG(LogTemp, Log, TEXT("DungeonIntro : 입력 잠금 %s (InputState=%d)"), bLocked ? TEXT("켜짐") : TEXT("꺼짐"), static_cast<int32>(InputState));

	if (bLocked)
	{
		if (InputState == EMetropiaPlayerControllerState::ECombat)
		{
			ChangePlayerControllerIMC(EMetropiaPlayerControllerState::ECinematic);
			ChangePlayerControllerState(EMetropiaPlayerControllerState::ECinematic);
		}
		SetIgnoreMoveInput(true);
		SetIgnoreLookInput(true);
		return;
	}

	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	if (InputState == EMetropiaPlayerControllerState::ECinematic)
	{
		ChangePlayerControllerIMC(EMetropiaPlayerControllerState::ECombat);
		ChangePlayerControllerState(EMetropiaPlayerControllerState::ECombat);
	}
}
