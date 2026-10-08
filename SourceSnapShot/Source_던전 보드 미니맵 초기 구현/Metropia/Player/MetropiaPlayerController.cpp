/**
 * @class : 블루프린트로 만들어 관리하기 위한 플레이어 컨트롤러 클래스입니다
 * @authors : 이창진
*/


#include "MetropiaPlayerController.h"

#include "Metropia/GameInstance/MetropiaGameInstance.h"
#include "Metropia/Player/MetropiaPlayerState.h"
#include "EnhancedInputSubsystems.h"
#include "Player/Inv_PlayerControllerComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Input/MetropiaAbilityInputComponent.h"
#include "Metropia/Input/MetropiaEnhancedInputComponent.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardInputComponent.h"

AMetropiaPlayerController::AMetropiaPlayerController()
{
	// AbilityInput 추가 (20260514 : 이창진)
	AbilityInputComponent = CreateDefaultSubobject<UMetropiaAbilityInputComponent>("AbilityInputComponent");
	// InventoryComponent 추가 (20260514 : 이창진)
	InventoryControllerComponent = CreateDefaultSubobject<UInv_PlayerControllerComponent>("InventoryControllerComponent");
	PlayerInventoryComponent = CreateDefaultSubobject<UInv_InventoryComponent>("PlayerInventoryComponent");
	// BattleBoardInput 추가 ( 260513 : 이성호 )
	BattleBoardInputComponent = CreateDefaultSubobject<UMetropiaBattleBoardInputComponent>("BattleBoardInputComponent");
}

void AMetropiaPlayerController::BeginPlay()
{
	Super::BeginPlay();
	check(MetropiaInputContext)

	if (UEnhancedInputLocalPlayerSubsystem* subSystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		subSystem->AddMappingContext(MetropiaInputContext, 0);
	}

	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;

	// 인풋 모드 관련 블루프린트에서 설정하던 내용을 여기서 한다
	FInputModeGameAndUI inputModeData;
	inputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	inputModeData.SetHideCursorDuringCapture(false);
	SetInputMode(inputModeData);

	TrySubmitLocalPlayerInfo();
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

	UMetropiaEnhancedInputComponent* MetropiaEngancedInputComponent = CastChecked<UMetropiaEnhancedInputComponent>(InputComponent);
	MetropiaEngancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMetropiaPlayerController::Move);
	MetropiaEngancedInputComponent->BindInputActions(MetropiaInputConfig, this, &ThisClass::InputTagPressed, &ThisClass::InputTagReleased, &ThisClass::InputTagHeld);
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
	switch (InputState)
	{
	case EMetropiaPlayerControllerState::ECombat:
		if (InventoryControllerComponent && InventoryControllerComponent->InputTagPressed(InputTag))
		{
			return;
		}
		if (AbilityInputComponent)
		{
			AbilityInputComponent->InputTagPressed(InputTag);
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
	switch (InputState)
	{
	case EMetropiaPlayerControllerState::ECombat:
		if (InventoryControllerComponent && InventoryControllerComponent->InputTagReleased(InputTag))
		{
			return;
		}
		if (AbilityInputComponent)
		{
			AbilityInputComponent->InputTagReleased(InputTag);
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
		if (InventoryControllerComponent && InventoryControllerComponent->InputTagHeld(InputTag))
		{
			return;
		}
		if (AbilityInputComponent)
		{
			AbilityInputComponent->InputTagHeld(InputTag);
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
 */
void AMetropiaPlayerController::ChangePlayerControllerState(EMetropiaPlayerControllerState NewState)
{
	// note 
	// 만약 InputState가 리플리케이션되야한다면?
	// 해당 함수 Server, Reliable로 변경
	// 그리고 InputState 리플리케이션되게 변경 후 서버쪽 한 번더 갱신하면 될 듯.
	
	InputState = NewState;
}