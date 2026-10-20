/*
* [261019] 전투 결과창 표시용 처치 수(KillCount) 추가
*/
// @date 2026-10-19
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MetropiaDungeonGameState.generated.h"

class AMetropiaBattleBoardMapManagerActor;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetropiaPlayerStateAdded, APlayerState*, PlayerState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetropiaPlayerStateRemoved, APlayerState*, PlayerState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChangeBoardRound, int32, CurrentRound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPostChangeBoardRound, int32, CurrentRound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChangeBoardTime, int32, CurrentRound);

class AMetropiaBattleBoardPlayerPieceActor;

/**
 * @class 보드 상태를 가지고 있는 GameState 클래스
 * @authors 이성호
 * @brief 현재 진행 턴 수, 자기장 상황등 모든 플레이어가 알아야하는 내용을 관리  
 */
UCLASS()
class METROPIA_API AMetropiaDungeonGameState : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	
	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;
	
	int32 GetLeftBoardTime() const;
	void SetLeftBoardTime(int32 value);
	
	int32 GetCurrentRound();
	void SetCurrentRound(int32 value);

	// 플레이어가 처치한 적 수. 서버(GameMode)가 올리고 클라이언트는 복제받아 결과창에서 읽는다.
	int32 GetKillCount() const { return KillCount; }
	void SetKillCount(int32 value);

	int32 GetMaxRound();
	int32 GetMaxLeftBoardTime();
	int32 GetMaxGamePlayTime();
	
	AMetropiaBattleBoardMapManagerActor* GetBattleBoardMapManager() const;
	void SetBattleBoardMapManager(AMetropiaBattleBoardMapManagerActor* InBattleBoardMapManager);
	
	// 라운드 증가 시 호출되는 델리게이트
	UPROPERTY()
	FOnChangeBoardRound OnChangeBoardRoundDelegate;
	
	// OnChangeBoardRoundDelegate 다음에 호출되는 델리게이트
	UPROPERTY()
	FPostChangeBoardRound OnPostChangeBoardRoundDelegate;
	
	UPROPERTY()
	FOnChangeBoardTime OnChangeBoardTimeDelegate;

	// AddPlayerState()가 호출될 때 호출되는 델리게이트
	UPROPERTY()
	FOnMetropiaPlayerStateAdded OnPlayerStateAddedDelegate;

	// RemovePlayerState()가 호출될 때 호출되는 델리게이트
	UPROPERTY()
	FOnMetropiaPlayerStateRemoved OnPlayerStateRemovedDelegate;
	
private:
	UPROPERTY(ReplicatedUsing = OnRep_BattleBoardMapManager)
	TObjectPtr<AMetropiaBattleBoardMapManagerActor> BattleBoardMapManager;
	
	UFUNCTION()
	void OnRep_BattleBoardMapManager();	
	
	// 라운드를 넘어가기 위한 남은 시간
	UPROPERTY(ReplicatedUsing = OnRep_LeftBoardTime)
	int32 LeftBoardTime = 0;
	
	UFUNCTION()
	void OnRep_LeftBoardTime();	
	
	// 최대 시간 ( LeftBoardTime 초기화용 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"), Category = "Board")	
	int32 MaxBoardTime = 5;
	
	// 현재 라운드
	UPROPERTY(ReplicatedUsing = OnRep_CurrentRound)
	int32 CurrentRound = 0;
	
	UFUNCTION()
	void OnRep_CurrentRound();

	UPROPERTY(Replicated)
	int32 KillCount = 0;

	// 최대 진행라운드 ( 해당 라운드에 도달하면 타이머 종료 )
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"), Category = "Board")
	int32 MaxRound = 10;
	
	UFUNCTION()
	void OnRep_PlayerPieceActors();
	
	// todo 게임 플레이 시간 진행되게 내용 추가하기 
	// 게임 남은 시간 
	UPROPERTY(ReplicatedUsing = OnRep_LeftGamePlayTime)
	uint32 LeftGamePlayTime = 0; // 초 단위
	
	UFUNCTION()
	void OnRep_LeftGamePlayTime();
	
	// 최대 게임 플레이 시간 ( 0이 되면 종료 )
	uint32 MaxGamePlayTime = 1200;	
};
