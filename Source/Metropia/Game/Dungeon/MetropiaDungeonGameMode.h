/*
* [261006] CombatGameMode에 상호작용 DT 초기화 기본 컴포넌트 추가
* @date 2026-10-06
*/
// [260914] 사운드서브시스템 리버브 이펙트 실행

/**
 * @class : 블루프린트로 만들어 관리하기 위한 게임모드 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MetropiaDungeonGameMode.generated.h"

class AMetropiaBattleBoardMapManagerActor;
class UMetropiaInteractionDataInitializerComponent;

UCLASS()
class METROPIA_API AMetropiaDungeonGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMetropiaDungeonGameMode();

	virtual void InitGameState() override;
	virtual void BeginPlay() override;	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	
	UFUNCTION()
	AMetropiaBattleBoardMapManagerActor* EnsureBattleBoardManager();
	
	// 라운드 타이머 설정 함수
	void SetBoardTimer();
	
	// 보드 타이머 정지 함수
	void StopBoardTimer();
	
	// 라운드 수 초기화 함수
	void ResetRound();
	
	// 시간 초기화
	void ResetTime();
	
	// 보드 타이머 핸들
	FTimerHandle BoardTimerHandle;
	
	void FinishMatch(); // 테스트 함수, 전투가 끝났음을 알리는 함수 ( 이성호 : 260622 )
	
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Interaction|Data")
	TObjectPtr<UMetropiaInteractionDataInitializerComponent> InteractionDataInitializerComponent;

	AActor* GetBattleBoardSpawnPointActor();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NodeMap")
	TSubclassOf<AMetropiaBattleBoardMapManagerActor> battleBoardMapManagerClass;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NodeMap")
	FName battleBoardSpawnPointTag = TEXT("BattleBoardSpawnPoint");
	
	UPROPERTY()
	TObjectPtr<AActor> cachedBattleBoardSpawnPointActor; // 찾은 스폰 위치 캐싱용
};
