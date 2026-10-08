#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaBattleBoardTypeDatas.h"
#include "Metropia/Components/BattleBoard/MetropiaBoardGraphComponent.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "MetropiaBattleBoardMapManagerActor.generated.h"

class AMetropiaRivalPlayerEnemy;
class AMetropiaBattleBoardPlatformActor;
class UMetropiaBoardRuleComponent;
class UMetropiaBoardSpawnComponent;

/**
 * @class 월드의 지하철 맵 엑터를 관리하는 매니저 엑터 클래스
 * @authors 이성호
 * @brief SubwayPlatformActor를 각 EStationLineType 개수에 따라 배열로 관리한다.
 */
UCLASS()
class METROPIA_API AMetropiaBattleBoardMapManagerActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaBattleBoardMapManagerActor();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	// 플랫폼 엑터 수집을 확인한다.
	void EnsureInitialized(); 

	const TMap<EStationLineType, FStationPlatformArray>& GetPlatformMap();
	
	// pvp 적 피스 위치 적용 함수
	void ApplyEnemyPieceActorToCurrentLocation();
	
	// 수집한 플랫폼 엑터 중 랜덤한 위치 값을 반환하는 함수
	FVector GetRandomSpawnLocation(bool bIsRivalSpawn, EStationLineType& outType, AMetropiaBattleBoardPlatformActor*& outPlatform);
	
	// 시작점에서 도착점으로 이동할 수 있는지 확인하는 함수
	bool CheckCanReachToDestination(const FSubwayLocationData& startData, const FSubwayLocationData& destinationData, int moveCount);
	
	// 플랫폼 상태를 설정하는 함수
	UFUNCTION(BlueprintCallable)
	void SetPlatformState(EStationLineType lineType, FName areaName, EPlatformStateType flag, bool bEnabled);
	
	// 탈출 노드 활성화 함수
	UFUNCTION(BlueprintCallable)
	void ActiveEscapeNodes(int num);
	
	// 현재 위치로부터 범위만큼 플랫폼 엑터들 얻기
	TArray<AMetropiaBattleBoardPlatformActor*> GetPlatformsInRange(const FSubwayLocationData& currentLocationData, int32 range);
	
	// BFS으로 start->end까지 가는데 거치는 배열 구하는 함수
	UFUNCTION(BlueprintCallable)
	bool FindPathBFS(const FSubwayLocationData& startLocationData, const FSubwayLocationData& endLocationData, TArray<FSubwayLocationData>& outPath);
	
	// 그래프 탐색 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UMetropiaBoardGraphComponent> GraphComponent;
	
	// 스폰 위치 선택 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UMetropiaBoardSpawnComponent> SpawnComponent;
	
	// 규칙 지정하는 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UMetropiaBoardRuleComponent> RuleComponent;

protected:
	virtual void BeginPlay() override;
	
private:	
	void SpawnPVPEnemies();
	
	// == PVP 적 관련 변수 ==
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy", meta = (AllowPrivateAccess = true))
	TSubclassOf<AMetropiaRivalPlayerEnemy> pvpEnemyClass;
	
	UPROPERTY(ReplicatedUsing = OnRep_PVPEnemies, EditAnywhere, BlueprintReadWrite, Category = "Enemy", meta = (AllowPrivateAccess = true))
	TArray<TObjectPtr<AMetropiaRivalPlayerEnemy>> pvpEnemies;
	
	UFUNCTION()
	void OnRep_PVPEnemies();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy", meta = (AllowPrivateAccess = true))
	int NumEnemies = 2;
};
