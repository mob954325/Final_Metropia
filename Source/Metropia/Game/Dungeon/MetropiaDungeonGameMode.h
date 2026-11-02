/*
* [261102] 태그 시퀀스 시작 연출 후 플레이를 시작하는 StartGameplay 추가
* @date 2026-11-02
* [261019] 전투 결과창 표시용 처치 수 집계(AddKillCount) 추가
* @date 2026-10-19
* [261008] Nakama 매치 결과 전송(FinishMatch) 제거
* @date 2026-10-08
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

class ACharacter;
class ALevelSequenceActor;
class AMetropiaBattleBoardMapManagerActor;
class AMetropiaPlayerController;
class ULevelSequencePlayer;
class UMetropiaInteractionDataInitializerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMetropiaGameplayStarted);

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

	// 플레이어가 적을 처치할 때 서버에서 호출해 GameState의 처치 수를 1 올린다.
	void AddKillCount();

	// 보드 타이머 핸들
	FTimerHandle BoardTimerHandle;

	// 시작 연출이 끝났거나(또는 연출이 없어서) 실제 플레이가 시작될 때 한 번 호출된다.
	UPROPERTY(BlueprintAssignable, Category="Intro")
	FOnMetropiaGameplayStarted OnGameplayStarted;

	// 연출 종료·중단 때 자동으로 호출된다. 중복 호출은 무시한다.
	UFUNCTION(BlueprintCallable, Category="Intro")
	void StartGameplay();

	UFUNCTION(BlueprintPure, Category="Intro")
	bool IsGameplayStarted() const { return bGameplayStarted; }

	UFUNCTION(BlueprintPure, Category="Intro")
	bool IsIntroPlaying() const { return bIntroPlaying; }

protected:
	// 이 태그가 붙은 LevelSequenceActor를 시작 연출로 재생한다. 없으면 연출 없이 바로 시작한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Intro")
	FName IntroSequenceTag = TEXT("IntroSequence");

	// 시퀀스 안에서 플레이어 폰을 대신하는 최상위 Possessable 바인딩의 이름
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Intro")
	FName IntroPlayerBindingName = TEXT("Player");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Interaction|Data")
	TObjectPtr<UMetropiaInteractionDataInitializerComponent> InteractionDataInitializerComponent;

	AActor* GetBattleBoardSpawnPointActor();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NodeMap")
	TSubclassOf<AMetropiaBattleBoardMapManagerActor> battleBoardMapManagerClass;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NodeMap")
	FName battleBoardSpawnPointTag = TEXT("BattleBoardSpawnPoint");
	
	UPROPERTY()
	TObjectPtr<AActor> cachedBattleBoardSpawnPointActor; // 찾은 스폰 위치 캐싱용

private:
	// BeginPlay 다음 틱에 호출된다. UFUNCTION인 것은 비공개 함수를 ProcessEvent로 부르는 테스트가 있기 때문이다.
	UFUNCTION()
	void BeginIntro();
	bool TryPlayIntroSequence();
	ALevelSequenceActor* FindIntroSequenceActor() const;
	void ReleaseIntroLock();

	UFUNCTION()
	void HandleIntroSequenceFinished();

	bool bGameplayStarted = false;
	bool bIntroPlaying = false;

	// 연출 동안만 쥐고 있는 플레이어. 종료 시 입력과 이동을 되돌린다.
	TWeakObjectPtr<AMetropiaPlayerController> IntroPlayerController;
	TWeakObjectPtr<ACharacter> IntroCharacter;

	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> ActiveIntroSequencePlayer;
};
