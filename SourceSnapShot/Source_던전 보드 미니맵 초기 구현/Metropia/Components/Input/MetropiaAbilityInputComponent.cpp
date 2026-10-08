#include "MetropiaAbilityInputComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardInputComponent.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaAbilityInputComponent::UMetropiaAbilityInputComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaAbilityInputComponent::InputTagPressed(FGameplayTag InputTag)
{
	UMetropiaAbilitySystemComponent* MetropiaASC = GetMetropiaAbilitySystemComponent();
	if (MetropiaASC && MetropiaASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().Player_InputPressed))
	{
		return;
	}

	if (InputTag.MatchesTagExact(FMetropiaGameplayTags::Get().InputTag_LMB))
	{
		bAutoRunning = false;

		if (const APlayerController* PlayerController = GetOwningPlayerController())
		{
			if (AMetropiaCharacter* MetropiaCharacter = PlayerController->GetPawn<AMetropiaCharacter>())
			{
				FVector CursorWorldLocation;
				if (GetCursorWorldLocation(CursorWorldLocation))
				{
					MetropiaCharacter->FaceTargetLocation(CursorWorldLocation);
				}
			}
		}
	}

	if (MetropiaASC)
	{
		MetropiaASC->InputTagPressed(InputTag);
	}
	
	// 맵 여는 키 확인 추가 ( 260515 : 이성호 )
	if (InputTag.MatchesTagExact(FMetropiaGameplayTags::Get().InputTag_M))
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
	if (!PlayerController->GetHitResultUnderCursor(ECC_Visibility, true, CursorHitResult) || !CursorHitResult.bBlockingHit)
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
	
	inputComp->OpenMap(playerCharacter);
	ownerPC->ChangePlayerControllerState(EMetropiaPlayerControllerState::EBoard);
}
