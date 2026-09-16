#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "MetropiaEnemyMapMoverComponent.generated.h"

class AMetropiaBattleBoardMapManagerActor;
class AMetropiaEnemyPieceActor;
/**
 * @brief 적 캐릭터 클래스가 사용하는 맵 이동 컴포넌트
 * @authors 이성호
 * @details 보드 맵 이동 관련 내용이 포함되어있다.
 *			타이머 생성 함수는 기존 타이머를 제거한다.
 *			상태 변경 시 기존 타이머를 제거한다. ( Aicontroller에서 설정 ) 
 *			
 *			타이머가 끝나고 타이머를 생성하려면 내부에서 Exsit함수로 구분해야한다.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UMetropiaEnemyMapMoverComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UMetropiaEnemyMapMoverComponent();
	
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void SpawnPieceActor();
	TObjectPtr<AMetropiaEnemyPieceActor> GetPieceActor();
	
	FSubwayLocationData GetCurrentLocationData() const;
	void SetCurrentLocationData(FSubwayLocationData data);
	
	FSubwayLocationData GetTargetLocationData() const;
	void SetTargetLocationData(FSubwayLocationData data);	
	
	void DecreaseMoveCount(int value); 
	int GetRemainMoveCount() const;
	
	// 랜덤한 딜레이로 노드를 이동하는 타이머 생성
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void CreateRandomMoveTimer();
	
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void CreateTargetMoveTimer(FSubwayLocationData targetData, float timerTime);
	
	// 피스 엑터를 스폰하고 위치를 초기화 하는 함수
	void InitPieceActor();
	
	// 이동할 경로 배열을 받는 함수
	void SetPathNodes(const TArray<FSubwayLocationData>& inPathNodes);
	
	// path 배열에서 하나 꺼내서 타이머로 이동
	UFUNCTION(BlueprintCallable)
	bool SetTargetLocationByPath();
	
	UFUNCTION(BlueprintCallable)
	bool TryCreateRandomMoveTimer();
	
	UFUNCTION(BlueprintCallable)
	void SetMinNodeMoveTime(float newMinNodeMoveTime);
	
	UFUNCTION(BlueprintCallable)
	void SetMaxNodeMoveTime(float newMaxNodeMoveTime);
	
	// 타이머 제거 함수
	UFUNCTION(BlueprintCallable)
	void ClearTimer();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMap", meta = (AllowPrivateAccess = true))
	TSubclassOf<AMetropiaEnemyPieceActor> EnemyPieceActorClass;	
	
	// 패트롤 가능 위치 확인용 태그 컨테이너
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	FGameplayTagContainer AllowedPatrolTags;

protected:
	// 움직입 횟수 초기화 함수	
	void ResetMoveCount();
	
	UFUNCTION()
	void MoveToRandomNodeLocation();
	
	UFUNCTION()
	void MoveToTargetNodeLocation(FSubwayLocationData targetData);
	
	// 델리게이트 추가를 위한 ResetMoveCount 래핑함수
	UFUNCTION()
	void ResetMovecountDelegateWrapper(int32 currentRound);
	
	// 라운드마다 호출되는 움직임 확인함수
	void CheckMove();
	
	// 해당 캐릭터가 이동 가능한 플랫폼인지 확인하는 변수
	bool IsPatrolRange(const AMetropiaBattleBoardPlatformActor* platform); 
	
private:
	void ClearPieceActor();	
	
	void ApplyCurrentSubwayLocation();
	
	void RandomMove();	
	bool TargetMove(const FSubwayLocationData& targetData);
	
	bool CheckAutority() const;
	
	FTimerHandle randomTimerHandle;
	
	// 이동 경로 배열
	UPROPERTY()
	TArray<FSubwayLocationData> pathNodes;
	
	// 사용하고 있는 보드 피스 엑터
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, 
		Category = "DungeonPlayerState|BattleBoardData", meta = (AllowPrivateAccess = true))
	TObjectPtr<AMetropiaEnemyPieceActor> PieceActor;
	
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
	
	// 현재 턴에서 움직일 수 있는 횟수
	UPROPERTY(ReplicatedUsing = OnRep_RemainMoveCount)
	int RemainMoveCount = 0;
	
	UFUNCTION()	
	void OnRep_RemainMoveCount();
		
	// 최대 움직일 수 있는 횟수
	int MaxMoveCount = 1;
	
	// 노드 이동 시 기다리는 최소 값
	UPROPERTY(ReplicatedUsing = OnRep_MinNodeMoveTime, EditDefaultsOnly, BlueprintReadWrite, 
		Category = "DungeonPlayerState|BattleBoardData", meta = (AllowPrivateAccess = true))
	float minNodeMoveTime = 12.f;
	
	UFUNCTION()
	void OnRep_MinNodeMoveTime();
	
	// 노드 이동 시 기다리는 최대 값
	UPROPERTY(ReplicatedUsing = OnRep_MaxNodeMoveTime, EditDefaultsOnly, BlueprintReadWrite, 
		Category = "DungeonPlayerState|BattleBoardData", meta = (AllowPrivateAccess = true))
	float maxNodeMoveTime = 32.f;
	
	UFUNCTION()
	void OnRep_MaxNodeMoveTime();
	
	// 이동에 사용할 인덱스 
	int32 currentPathIndex = 0;
};