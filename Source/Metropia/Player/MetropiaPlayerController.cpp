/*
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

/**
 * @class : 블루프린트로 만들어 관리하기 위한 플레이어 컨트롤러 클래스입니다
 * @authors : 이창진
*/


#include "MetropiaPlayerController.h"

#include "Metropia/GameInstance/MetropiaGameInstance.h"
#include "Metropia/Player/MetropiaPlayerState.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/DataTable.h"
#include "Dungeon/MetropiaDungeonPlayerState.h"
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
#include "Metropia/Components/Cheat/MetropiaCheatControllerComponent.h"
#include "Metropia/Components/Combat/CombatDeathEffectController.h"
#include "NakamaSubsystem.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionWidgetController.h"
#include "UObject/ConstructorHelpers.h"

AMetropiaPlayerController::AMetropiaPlayerController()
{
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

	// 인풋 모드 관련 블루프린트에서 설정하던 내용을 여기서 한다
	FInputModeGameAndUI inputModeData;
	inputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	inputModeData.SetHideCursorDuringCapture(false);
	SetInputMode(inputModeData);

	TrySubmitLocalPlayerInfo();
	BindInventoryEquipmentEvents();
	TryEquipInitialWeapon();

	LoginToNakama();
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

void AMetropiaPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNakamaSubsystem* Nakama = GameInstance->GetSubsystem<UNakamaSubsystem>())
		{
			Nakama->OnNakamaAuthSucceeded.RemoveDynamic(this, &ThisClass::HandleNakamaAuthSucceeded);
		}
	}

	Super::EndPlay(EndPlayReason);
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

/**
 * @brief Nakama 계정 등록 서버 함수
 * @author 이성호
 * @param InUserId 등록 유저 아이디
 */
void AMetropiaPlayerController::ServerSetNakamaUserId_Implementation(const FString& InUserId)
{
	AMetropiaDungeonPlayerState* PS = GetPlayerState<AMetropiaDungeonPlayerState>();
	if (!PS)
	{
		return;
	}

	PS->SetNakamaUserId(InUserId);
	UE_LOG(LogTemp, Warning, TEXT("[Nakama] SetNakamaUserId: %s"), *InUserId);
}

// 기본 움직임 함수
void AMetropiaPlayerController::Move(const FInputActionValue& InputActionValue)
{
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
			WeaponMeshFragment->GetAttachSocketName(),
			WeaponMeshFragment->GetRelativeTransform());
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

void AMetropiaPlayerController::HandleNakamaAuthSucceeded(const FString& NakamaUserId)
{
	if (!IsLocalController() || NakamaUserId.IsEmpty())
	{
		return;
	}

	ServerSetNakamaUserId(NakamaUserId);
}

/**
 * @brief Nakama로 로그인하는 함수
 * @author 이성호
 * @note TAG : 나카마 로그인 시작 - 플레이어한테 UID를 부여한다.
 */
void AMetropiaPlayerController::LoginToNakama()
{
	// Nakama Player
	if (IsLocalController())
	{
		if (UNakamaSubsystem* Nakama = GetGameInstance()->GetSubsystem<UNakamaSubsystem>())
		{
			Nakama->OnNakamaAuthSucceeded.AddUniqueDynamic(this, &ThisClass::HandleNakamaAuthSucceeded);

			if (Nakama->IsLoggedIn())
			{
				HandleNakamaAuthSucceeded(Nakama->GetNakamaUserId());
				return;
			}

			if (!Nakama->RestoreCachedSession())
			{
				Nakama->LoginAsGuest();
			}
		}
	}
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
}
