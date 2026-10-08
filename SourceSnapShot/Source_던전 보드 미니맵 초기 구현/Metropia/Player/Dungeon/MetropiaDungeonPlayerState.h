#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardTypeDatas.h"
#include "Metropia/Player/MetropiaPlayerState.h"
#include "MetropiaDungeonPlayerState.generated.h"

class AMetropiaBattleBoardPlayerPieceActor;
class AMetropiaBattleBoardPlatformActor;

/** 
 * @struct linetype과 미니맵 노드 엑터 묶음 구조체 
 * @authors 이성호
 */
USTRUCT(BlueprintType)
struct FSubwayLocationData
{
	GENERATED_BODY()
	
	// 라인 타입
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	EStationLineType lineType;
	
	// 역 엑터
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<AMetropiaBattleBoardPlatformActor> nodeActor;
};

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
	
	void SetPlayerPiece(AMetropiaBattleBoardPlayerPieceActor* playerPiece);	
	TObjectPtr<AMetropiaBattleBoardPlayerPieceActor> GetPlayerPieceActor();
	
	FSubwayLocationData GetCurrentLocationData() const;
	void SetCurrentLocationData(FSubwayLocationData data);
	
	FSubwayLocationData GetTargetLocationData() const;
	void SetTargetLocationData(FSubwayLocationData data);	
	
	void DecreaseMoveCount(int value); // note : 사용은 안하지만 아직 위치 이동 관련 로직이 없어서 제거 안함
	int GetRemainMoveCount() const;

protected:	
	// 움직입 횟수 초기화 함수	
	void ResetMoveCount();
	
	// 델리게이트 추가를 위한 ResetMoveCount 래핑함수
	UFUNCTION()
	void ResetMovecountDelegateWrapper(int32 currentRound);
	
	// 라운드마다 호출되는 움직임 확인함수
	void CheckMove();
	
private:
	UFUNCTION()
	void ApplyCurrentSubwayLocation();
	
	// 사용하고 있는 보드 피스 엑터
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, 
		Category = "DungeonPlayerState|BattleBoardData", meta = (AllowPrivateAccess = true))
	TObjectPtr<AMetropiaBattleBoardPlayerPieceActor> PlayerPieceActor;
	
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
};
