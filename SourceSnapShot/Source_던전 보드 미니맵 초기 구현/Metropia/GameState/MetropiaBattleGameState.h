/**
*@class Battle게임모드에 쓰는 GameState입니다.
 *@brief 월드 미니맵에 이벤트를 전달하기 위해 만들어진 GameState입니다.
 *@authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MetropiaBattleGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerStateAddSignature, APlayerState*, PlayerState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerStateRemovedSignature, APlayerState*, PlayerState);

UCLASS()
class METROPIA_API AMetropiaBattleGameState : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintAssignable)
	FOnPlayerStateAddSignature OnPlayerStateAdd;
	UPROPERTY(BlueprintAssignable)
	FOnPlayerStateRemovedSignature OnPlayerStateRemoved;
	
	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;
};
