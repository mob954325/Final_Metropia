#pragma once

#include "CoreMinimal.h"
#include "Metropia/Player/MetropiaPlayerState.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "MetropiaDungeonPlayerState.generated.h"

class AMetropiaBattleBoardPlatformActor;
class AMetropiaDungeonPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCurrentSubwayLocationChanged, AMetropiaDungeonPlayerState*, PlayerState);

/**
 * @class 설정에 필요한 값을 가지고 있는 PlayerState * 
 * @authors 이성호
 * @brief 위치 보드 인덱스를 소유하고 있다. 보드에서 사용하는 규칙 내용을 가지고 있다 ( 남은 움직임 수 등등 )
 * note : 기존 PlayerState였음, 정상작동하면 해당 줄 제거
 */
UCLASS()
class METROPIA_API AMetropiaDungeonPlayerState : public AMetropiaPlayerState
{
	GENERATED_BODY()
	
public:
	virtual void BeginPlay() override;	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	FSubwayLocationData GetCurrentLocationData() const;
	void SetCurrentLocationData(FSubwayLocationData data);
	
	UPROPERTY()
	FOnCurrentSubwayLocationChanged OnCurrentSubwayLocationChangedDelegate;
	
	FSubwayLocationData GetTargetLocationData() const;
	void SetTargetLocationData(FSubwayLocationData data);	
	
	void DecreaseMoveCount(int value); // note : 사용은 안하지만 아직 위치 이동 관련 로직이 없어서 제거 안함
	int GetRemainMoveCount() const;

	// 노드 맵 이동 시 호출되는 함수
	UFUNCTION(Server, Reliable)
	void CreateMoveTimer();
	
	UFUNCTION()
	void CloseBattleBoard();
	
	UFUNCTION()
	float GetMoveTimerDelay() const;
	
	FString GetNakamaUserId() const;
	void SetNakamaUserId(FString userId);
	
	// 테스트용 스코어 내용 : ( 이성호 : 260622 )
	int32 Kills = 0;
	int32 Score = 0;
	bool bIsWinner = true; // 테스트로 true 설정 ( note : false면 winner id가 빈다. )
	
protected:	
	// 움직입 횟수 초기화 함수	
	void ResetMoveCount();
	
	UFUNCTION()
	void MoveToTargetNodeLocation();
	
	// 델리게이트 추가를 위한 ResetMoveCount 래핑함수
	UFUNCTION()
	void OnRoundChangeDelegateWrapper(int32 currentRound);
	
	// 라운드마다 호출되는 움직임 확인함수
	void CheckMove();
	
private:	
	// 현재 플레이어가 있는 값
	UPROPERTY(ReplicatedUsing = OnRep_CurrentSubWayLocationData, VisibleAnywhere, BlueprintReadOnly, 
		Category = "DungeonPlayerState|BattleBoardData", meta = (AllowPrivateAccess = true))
	FSubwayLocationData CurrentSubWayLocationData;
	
	UFUNCTION()
	void OnRep_CurrentSubWayLocationData();	
	
	// 다음 라운드에 이동할 값
	UPROPERTY(ReplicatedUsing = OnRep_TargetSubWayLocationData, VisibleAnywhere, BlueprintReadOnly, 
		Category = "DungeonPlayerState|BattleBoardData", meta = (AllowPrivateAccess = true))
	FSubwayLocationData TargetSubWayLocationData;
	
	UFUNCTION()
	void OnRep_TargetSubWayLocationData();
	
	// 최대 움직일 수 있는 횟수
	int MaxMoveCount = 1; // note : 이게 변동될 여지가 있으면 이것도 리플리케이트하기.
	
	// 현재 턴에서 움직일 수 있는 횟수
	UPROPERTY(ReplicatedUsing = OnRep_RemainMoveCount)
	int RemainMoveCount = 0;
	
	UFUNCTION()	
	void OnRep_RemainMoveCount();
	
	// 이동 시 만들어지는 타이머 핸들a
	FTimerHandle moveTimerHandle;
	
	// 타이머 딜레이
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DungeonPlayerState|BattleBoardData", meta = (AllowPrivateAccess = true))
	float moveTimerDelay = 3.f;
	
	// Nakama 계정 유저 아이디 
	UPROPERTY(ReplicatedUsing = OnRep_NakamaUserId)
	FString NakamaUserId = "";
	
	UFUNCTION()
	void OnRep_NakamaUserId();
};
