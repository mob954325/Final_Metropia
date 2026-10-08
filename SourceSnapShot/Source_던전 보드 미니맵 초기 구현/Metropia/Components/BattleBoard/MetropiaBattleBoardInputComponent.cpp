#include "MetropiaBattleBoardInputComponent.h"

#include <GameFramework/Character.h>

#include "MetropiaBattleBoardMapComponent.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapActor.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapNodeActor.h"

UMetropiaBattleBoardInputComponent::UMetropiaBattleBoardInputComponent()
{
	// bShowMouseCursor = true;
}

void UMetropiaBattleBoardInputComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UMetropiaBattleBoardInputComponent::InputTagPressed(FGameplayTag InputTag)
{
	if (InputTag.MatchesTagExact(FMetropiaGameplayTags::Get().InputTag_M))
	{
		CloseBattleBoard();	
	}
	
	if (InputTag.MatchesTagExact(FMetropiaGameplayTags::Get().InputTag_LMB))
	{
		OnClickNode();	
	}
}

void UMetropiaBattleBoardInputComponent::InputTagReleased(FGameplayTag InputTag)
{
}

void UMetropiaBattleBoardInputComponent::InputTagHeld(FGameplayTag InputTag)
{
}

/**
 * @brief 클릭 이벤트 
 * @details 클릭한 위치의 엑터의 태그가 BoardNode인지 확인하고 이동 요청을 한다. ( 이동 예약 )
 * todo : 컨트롤러 클릭 이벤트 함수임
 */
void UMetropiaBattleBoardInputComponent::OnClickNode()
{
	APlayerController* pc = Cast<APlayerController>(GetOwner());
	if (!pc)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OnClick : PlayerController is nullptr"));
		return;
	}
	
	FHitResult hitResult;		
	bool bIsHit = pc->GetHitResultUnderCursorByChannel(
					UEngineTypes::ConvertToTraceType(ECC_Visibility), 
					false,
					hitResult);	
	
	if (!bIsHit)
	{
		return;		
	}
	
	UPrimitiveComponent* hitComponent = hitResult.GetComponent();
	if (!hitComponent || !hitComponent->ComponentHasTag(TEXT("BoardNode")))
	{
		return;
	}
	
	UE_LOG(LogTemp, Display, TEXT("UMetropiaBattleBoardInputComponent::OnClick : Hit Result Found"));
	
	AMetropiaBattleBoardMapNodeActor* noteActor = 
		Cast<AMetropiaBattleBoardMapNodeActor>(hitResult.GetActor());
	
	// BoardNode Tag를 가진 오브젝트 인지 확인
	if (!noteActor)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OnClick : Hit NodeActor is nullptr"));
		return;
	}
	
	AMetropiaCharacter* character = Cast<AMetropiaCharacter>(pc->GetCharacter());	
	if (!character)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OnClick : HAMetropiaCharacter is nullptr"));
		return;
	}
	
	UMetropiaBattleBoardMapComponent* boardMapComponent =
		character->FindComponentByClass<UMetropiaBattleBoardMapComponent>();

	if (!boardMapComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OnClick : BoardMapComponent is nullptr"));
		return;
	}
	
	AMetropiaDungeonPlayerState* dungeonPlayerState = pc->GetPlayerState<AMetropiaDungeonPlayerState>();
	if (!dungeonPlayerState)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OnClick : dungeonPlayerState is nullptr"));
		return;
	}

	boardMapComponent->RequestServerToMoveMap(dungeonPlayerState, noteActor);
}

bool UMetropiaBattleBoardInputComponent::IsValidMove(const int targetIndex)
{
	return false;
}

void UMetropiaBattleBoardInputComponent::OpenMap(ACharacter* character)
{
	if (!character)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OpenMap : Character is nullptr"));
		return; 
	}	
	
	if (!character->IsLocallyControlled())
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBattleBoardInputComponent::OpenMap : %s is not locally controlled"), *character->GetName());
		return; 
	}
	
	UMetropiaBattleBoardMapComponent* mapComp = character->GetComponentByClass<UMetropiaBattleBoardMapComponent>();
	if (!mapComp)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::OpenMap : UMetropiaBattleBoardMapComponent is nullptr"));
		return;
	}
	
	mapComp->SetMiniMapHidden(false);
}

void UMetropiaBattleBoardInputComponent::CloseMap(ACharacter* character)
{
	if (!character)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OpenMap : Character is nullptr"));
		return; 
	}	
	
	if (!character->IsLocallyControlled())
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBattleBoardInputComponent::OpenMap : %s is not locally controlled"), *character->GetName());
		return; 
	}
	
	UMetropiaBattleBoardMapComponent* mapComp = character->GetComponentByClass<UMetropiaBattleBoardMapComponent>();
	if (!mapComp)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::OpenMap : UMetropiaBattleBoardMapComponent is nullptr"));
		return;
	}
	
	mapComp->SetMiniMapHidden(true);
}

/**
 * @brief 배틀 보드를 닫는 함수
 * @author 이성호
 * @details 활성화된 배틀 보드를 닫고 PlayerController의 InputState를 ECombat으로 되돌리는 함수
 */
void UMetropiaBattleBoardInputComponent::CloseBattleBoard()
{
	APlayerController* pc = Cast<APlayerController>(GetOwner());
	if (!pc)
	{
		return;
	}
	
	AMetropiaPlayerController* ownerPC = Cast<AMetropiaPlayerController>(pc);
	if (!ownerPC)
	{
		return;
	}
	
	UMetropiaBattleBoardInputComponent* inputComp = ownerPC->GetComponentByClass<UMetropiaBattleBoardInputComponent>();
	if (!inputComp)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerController::OpenMap : inputComp is nullptr"));
		return;
	}
	
	AMetropiaCharacter* character = Cast<AMetropiaCharacter>(ownerPC->GetCharacter());
	inputComp->CloseMap(character);
	ownerPC->ChangePlayerControllerState(EMetropiaPlayerControllerState::ECombat);
}