#include "MetropiaAbilityInputComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardInputComponent.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"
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
		// 전투 중에는 몸통 회전(UMetropiaCombatMouseChasing)이 매 프레임 조준점을 본다. 여기서 클릭 지점으로 스냅하면
		// 그 점(카메라 셰이크 포함, 조준 높이 보정 없음)이 조준점과 달라 쏘는 프레임에만 몸이 꺾였다가 다음 프레임에 돌아왔다
		// (측정: 한 발마다 몸 yaw 100.71 → 93.35 → 100.71). 사격 어빌리티의 같은 스냅은 KAN-477에서 이미 뺐다. ( 261016 )
		const UMetropiaCombatMouseChasing* MouseChasing = MetropiaCharacter->FindComponentByClass<UMetropiaCombatMouseChasing>();
		if (MouseChasing && MouseChasing->IsActive())
		{
			return;
		}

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

	// 결과창이 떠 있으면 어빌리티 입력을 삼킨다. ( 261016 : KAN-992 )
	if (MetropiaASC && ShouldSwallowForBattleResult(
		MetropiaASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_BattleResultOpen),
		InputTag, ToggleInventoryInputTag))
	{
		return;
	}

	// 스킬이 바닥 위치를 고르는 중이면 좌/우클릭의 뜻이 바뀐다. ( KAN-720 )
	//
	// 좌클릭은 사격이 아니라 확정, 우클릭은 조준이 아니라 취소다. GAS의 Confirm/Cancel로
	// 돌려주고 여기서 끊는다. 끊지 않으면 타게팅하는 내내 총이 발사된다.
	//
	// 어빌리티가 직접 좌클릭을 기다리지 못하는 이유는, UAbilityTask_WaitInputPress가
	// "그 어빌리티를 켠 입력"만 기다리기 때문이다. 총알 세례는 2번 키로 켜지므로 좌클릭은
	// 그 경로로 오지 않는다.
	if (MetropiaASC)
	{
		const bool bTargeting =
			MetropiaASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_SkillTargeting);

		switch (ResolveSkillTargetingAction(bTargeting, InputTag, /*bIsPressed=*/true))
		{
		case EMetropiaSkillTargetingAction::Confirm:
			MetropiaASC->LocalInputConfirm();
			return;

		case EMetropiaSkillTargetingAction::Cancel:
			MetropiaASC->LocalInputCancel();
			return;

		case EMetropiaSkillTargetingAction::Swallow:
			return;

		default:
			break;
		}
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
		// 눌림을 삼켰으면 떼기도 삼켜야 한다. 떼기만 통과시키면 결과창이 뜨기 직전에
		// 눌러 둔 입력이 결과창에서 떼어지면서 어빌리티가 끝나는 것처럼 처리된다. ( 261016 : KAN-992 )
		if (ShouldSwallowForBattleResult(
			MetropiaASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_BattleResultOpen),
			InputTag, ToggleInventoryInputTag))
		{
			return;
		}

		MetropiaASC->InputTagReleased(InputTag);
	}
}

void UMetropiaAbilityInputComponent::InputTagHeld(FGameplayTag InputTag)
{
	UMetropiaAbilitySystemComponent* MetropiaASC = GetMetropiaAbilitySystemComponent();
	if (!MetropiaASC)
	{
		return;
	}

	// 총은 눌림만으로 나가지 않는다. 연사 때문에 유지 입력도 활성화를 시도한다.
	// 눌림만 막고 여기를 열어두면 확정한 바로 다음 프레임에 총이 발사된다. ( KAN-720 QA )
	//
	// 결과창도 같은 이유로 여기를 막아야 한다. 눌림만 막으면 누른 채로 결과창이 뜰 때
	// 유지 입력이 계속 들어와 연사가 이어진다. ( 261016 : KAN-992 )
	if (ShouldSwallowForBattleResult(
		MetropiaASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_BattleResultOpen),
		InputTag, ToggleInventoryInputTag))
	{
		return;
	}

	const bool bTargeting =
		MetropiaASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_SkillTargeting);

	if (ResolveSkillTargetingAction(bTargeting, InputTag, /*bIsPressed=*/false)
		!= EMetropiaSkillTargetingAction::PassThrough)
	{
		return;
	}

	MetropiaASC->InputTagHeld(InputTag);
}

bool UMetropiaAbilityInputComponent::ShouldSwallowForBattleResult(
	const bool bIsBattleResultOpen, const FGameplayTag& InputTag, const FGameplayTag& ToggleInventoryTag)
{
	if (!bIsBattleResultOpen)
	{
		return false;
	}

	// 인벤토리 토글은 통과시킨다. 결과창에서 전리품을 확인하려면 열려야 한다.
	if (ToggleInventoryTag.IsValid() && InputTag.MatchesTagExact(ToggleInventoryTag))
	{
		return false;
	}

	return true;
}

EMetropiaSkillTargetingAction UMetropiaAbilityInputComponent::ResolveSkillTargetingAction(
	const bool bIsTargeting, const FGameplayTag& InputTag, const bool bIsPressed)
{
	if (!bIsTargeting)
	{
		return EMetropiaSkillTargetingAction::PassThrough;
	}

	const FMetropiaGameplayTags& Tags = FMetropiaGameplayTags::Get();

	const bool bIsLeft = InputTag.MatchesTagExact(Tags.InputTag_LMB);
	const bool bIsRight = InputTag.MatchesTagExact(Tags.InputTag_RMB);

	// 이동, 구르기, 재장전은 타게팅 중에도 그대로 살아 있어야 한다.
	if (!bIsLeft && !bIsRight)
	{
		return EMetropiaSkillTargetingAction::PassThrough;
	}

	// 유지되는 동안은 삼키기만 한다. 확정을 매 프레임 반복하면 안 된다.
	if (!bIsPressed)
	{
		return EMetropiaSkillTargetingAction::Swallow;
	}

	return bIsLeft ? EMetropiaSkillTargetingAction::Confirm : EMetropiaSkillTargetingAction::Cancel;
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
