#include "MetropiaBattleBoardInputComponent.h"

#include <GameFramework/Character.h>

#include "MetropiaBattleBoardMapComponent.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapNodeActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Audio/MetropiaNodemapSound.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"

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
	if (InputTag.MatchesTagExact(FMetropiaGameplayTags::Get().InputTag_BattleBoard_M))
	{
		CloseBattleBoard();	
	}
	
	if (InputTag.MatchesTagExact(FMetropiaGameplayTags::Get().InputTag_BattleBoard_LMB))
	{
		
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
 *			컨트롤러 클릭 이벤트 함수임
 *			[260706] 이동방식 변경에 따라 사용 안함. 대신 플레이어가 직접 이동함.
 * @note	TAG: 미니맵 노드 클릭 - 맵 이동 시작 ( 순간이동 )
 */
void UMetropiaBattleBoardInputComponent::OnClickNode()
{
	APlayerController* pc = Cast<APlayerController>(GetOwner());
	if (!pc)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OnClick : PlayerController is nullptr"));
		return;
	}

	AMetropiaBattleBoardMapNodeActor* nodeActor = GetClickedNode(pc);
	
	// AMetropiaBattleBoardMapNodeActor 오브젝트 인지 확인
	if (!nodeActor)
	{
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
	
	AMetropiaDungeonPlayerState* ps = pc->GetPlayerState<AMetropiaDungeonPlayerState>();
	if (!ps)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardInputComponent::OnClick : dungeonPlayerState is nullptr"));
		return;
	}

	FMetropiaNodemapSound::Play(this, EMetropiaNodemapSoundEvent::Click);
	boardMapComponent->RequestServerToMoveMap(ps, nodeActor);
	
	CreateCloseBattleBoardTimer(ps->GetMoveTimerDelay());
	nodeActor->OnClick();
}

AMetropiaBattleBoardMapNodeActor* UMetropiaBattleBoardInputComponent::GetClickedNode(APlayerController* pc) const
{
	if (!pc)
	{
		return nullptr;		
	}
		
	FHitResult hitResult;		
	bool bIsHit = pc->GetHitResultUnderCursorByChannel(
					UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel2), 
					false,
					hitResult);	
	
	if (!bIsHit)
	{
		return nullptr;		
	}
	
	return	Cast<AMetropiaBattleBoardMapNodeActor>(hitResult.GetActor());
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
	FMetropiaNodemapSound::Play(this, EMetropiaNodemapSoundEvent::Open);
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
	FMetropiaNodemapSound::Play(this, EMetropiaNodemapSoundEvent::Close);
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
	
	if (ownerPC->GetBattleBoardToggleLocked())
	{
		return;		
	}
	
	inputComp->CloseMap(character);
	ownerPC->ChangePlayerControllerIMC(EMetropiaPlayerControllerState::ECombat);
	ownerPC->ChangePlayerControllerState(EMetropiaPlayerControllerState::ECombat);
}

void UMetropiaBattleBoardInputComponent::CloseBattleBoardEvent()
{
	CloseBattleBoard();
}

void UMetropiaBattleBoardInputComponent::CreateCloseBattleBoardTimer(float time)
{
	AActor* actor = Cast<AActor>(GetOwner());
	if (!actor)
	{
		return;
	}
	
	actor->GetWorldTimerManager().SetTimer(
		CloseBattleBoardTimerHandle,
		this,
		&UMetropiaBattleBoardInputComponent::CloseBattleBoardEvent,
		time,
		false);
}
