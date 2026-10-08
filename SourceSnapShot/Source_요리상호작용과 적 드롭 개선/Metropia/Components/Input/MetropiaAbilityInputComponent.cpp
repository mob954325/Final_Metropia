#include "MetropiaAbilityInputComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardInputComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaAbilityInputComponent::UMetropiaAbilityInputComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaAbilityInputComponent::OpenInventoryWidget()
{
	if (AMetropiaPlayerController* MetropiaPlayerController = UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(this))
	{
		if (MetropiaPlayerController->GetInventoryToggleLocked()) return;
		MetropiaPlayerController->SetInventoryToggleLocked(true);
		if (UInv_InventoryControllerComponent* InventoryControllerComponent = MetropiaPlayerController->GetInventoryControllerComponent())
		{
			InventoryControllerComponent->ToggleInventory();
		}
		MetropiaPlayerController->ChangePlayerControllerIMC(EMetropiaPlayerControllerState::EInventory);
		MetropiaPlayerController->ChangePlayerControllerState(EMetropiaPlayerControllerState::EInventory);
	}
}

void UMetropiaAbilityInputComponent::InteractItem()
{
	if (UMetropiaInventoryControllerComponent* InventoryControllerComponent = UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(this))
	{
		InventoryControllerComponent->PrimaryInteract();
	}
}

void UMetropiaAbilityInputComponent::CursorTrace()
{
	bAutoRunning = false;

	if (AMetropiaCharacter* MetropiaCharacter = UMetropiaBlueprintFunctionLibrary::GetMetropiaCharacter(this))
	{
		FVector CursorWorldLocation;
		if (GetCursorWorldLocation(CursorWorldLocation))
		{
			MetropiaCharacter->FaceTargetLocation(CursorWorldLocation);
		}
	}
}

void UMetropiaAbilityInputComponent::InputTagPressed(FGameplayTag InputTag)
{
	// 인벤토리 토글 (2026 06 05 : 이창진)
	// 전투 -> 인벤토리
	if (InputTag.MatchesTagExact(ToggleInventoryInputTag))
	{
		OpenInventoryWidget();
		return;
	}
	
	UMetropiaAbilitySystemComponent* MetropiaASC = GetMetropiaAbilitySystemComponent();
	if (MetropiaASC && MetropiaASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().Player_InputPressed))
	{
		return;
	}

	if (UMetropiaInventoryControllerComponent* InventoryControllerComponent = UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(this))
	{
		if (InventoryControllerComponent->InputTagPressed(InputTag))
		{
			return;
		}
	}

	// 마우스 좌클릭
	if (InputTag.MatchesTagExact(PrimaryInteractInputTag))
	{
		// 커서 트레이스
		CursorTrace();
		
		// 아이템 파밍하기 (2026 06 05 : 이창진)
		// InteractItem(); // 아이템 F 획득으로 변경해서 해당 줄 주석 처리
	}

	// AbilitySystemComponent 인풋 (2026 06 05 : 이창진)
	if (MetropiaASC)
	{
		MetropiaASC->InputTagPressed(InputTag);
	}
	
	// 맵 여는 키 확인 추가 ( 260515 : 이성호 )
	if (InputTag.MatchesTagExact(FMetropiaGameplayTags::Get().InputTag_BattleBoard_M))
	{
		TryOpenBattleBoard();
	}
}

void UMetropiaAbilityInputComponent::InputTagReleased(FGameplayTag InputTag)
{
	if (UMetropiaAbilitySystemComponent* MetropiaASC = GetMetropiaAbilitySystemComponent())
	{
		MetropiaASC->InputTagReleased(InputTag);
	}
}

void UMetropiaAbilityInputComponent::InputTagHeld(FGameplayTag InputTag)
{
	if (UMetropiaAbilitySystemComponent* MetropiaASC = GetMetropiaAbilitySystemComponent())
	{
		MetropiaASC->InputTagHeld(InputTag);
	}
}

bool UMetropiaAbilityInputComponent::HasMatchingGameplayTag(const FGameplayTag& GameplayTag) const
{
	const UMetropiaAbilitySystemComponent* MetropiaASC = GetMetropiaAbilitySystemComponent();
	return MetropiaASC && MetropiaASC->HasMatchingGameplayTag(GameplayTag);
}

APlayerController* UMetropiaAbilityInputComponent::GetOwningPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

UMetropiaAbilitySystemComponent* UMetropiaAbilityInputComponent::GetMetropiaAbilitySystemComponent() const
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	APawn* ControlledPawn = PlayerController ? PlayerController->GetPawn<APawn>() : nullptr;
	return Cast<UMetropiaAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ControlledPawn));
}

bool UMetropiaAbilityInputComponent::GetCursorWorldLocation(FVector& OutCursorWorldLocation) const
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController)
	{
		return false;
	}

	FHitResult CursorHitResult;
	if (!PlayerController->GetHitResultUnderCursor(ECC_GameTraceChannel3, true, CursorHitResult) || !CursorHitResult.bBlockingHit)
	{
		return false;
	}

	OutCursorWorldLocation = CursorHitResult.ImpactPoint;
	return true;
}

/** 
 * @brief 배들 보드 맵 여는 함수
 * @author 이성호
 * @details 배틀 보드 여는 걸 시도하고 성공하면 PlayerController의 InputState를 EBoard로 변경한다.
 */
void UMetropiaAbilityInputComponent::TryOpenBattleBoard()
{
	APlayerController* pc = GetOwningPlayerController();
	if (!pc)
	{
		return;
	}
	
	AMetropiaPlayerController* ownerPC = Cast<AMetropiaPlayerController>(pc);
	if (!ownerPC)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaAbilityInputComponent::ChangeInputStateToBoard : playerCharacter is nullptr"));
		return;
	}
	
	AMetropiaCharacter* playerCharacter = Cast<AMetropiaCharacter>(ownerPC->GetCharacter());
	if (!playerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaAbilityInputComponent::ChangeInputStateToBoard : playerCharacter is nullptr"));
		return;
	}
	
	UMetropiaBattleBoardInputComponent* inputComp = ownerPC->GetComponentByClass<UMetropiaBattleBoardInputComponent>();
	if (!inputComp)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaAbilityInputComponent::ChangeInputStateToBoard : UMetropiaBattleBoardInputComponent is not created to character"));		
		return;
	}
	
	// 보드로 상태 변경
	if (ownerPC->GetBattleBoardToggleLocked())
	{
		return;		
	}
	
	ownerPC->SetBattleBoardToggleLocked(true);
	
	ownerPC->ChangePlayerControllerIMC(EMetropiaPlayerControllerState::EBoard);
	ownerPC->ChangePlayerControllerState(EMetropiaPlayerControllerState::EBoard);
	inputComp->OpenMap(playerCharacter);
}
