/**
 * @class : 블루프린트로 만들어 관리하기 위한 게임모드 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MetropiaDungeonGameMode.generated.h"

class AMetropiaBattleBoardMapManagerActor;

UCLASS()
class METROPIA_API AMetropiaDungeonGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	
	AMetropiaBattleBoardMapManagerActor* FindMapManager();
	
	// 라운드 타이머 설정 함수
	void SetBoardTimer();
	
	// 보드 타이머 정지 함수
	void StopBoardTimer();
	
	// 라운드 수 초기화 함수
	void ResetRound();
	
	// 시간 초기화
	void ResetTime();
	
	FTimerHandle BoardTimerHandle;
};
