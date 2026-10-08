#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyAIControllerBase.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "Metropia/Enemy/MetropiaEnemyDatas.h"
#include "MetropiaRivalEnemyAIController.generated.h"

class AMetropiaBattleBoardMapManagerActor;
class UMetropiaEnemyMapMoverComponent;
/**
 * @brief RivalPlayerEnemy 캐릭터 클래스가 사용하는 AIController
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaRivalEnemyAIController : public AMetropiaEnemyAIControllerBase
{
	GENERATED_BODY()
	
public:
	void OnPossess(APawn* InPawn) override;
	
	UFUNCTION(BlueprintCallable)
	void SetNodeMoveState(ENodeMoveState newState);
	
	UFUNCTION(BlueprintCallable)
	void SetNoiseMoveTarget(const FSubwayLocationData& inData);
	
protected:
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
private:
	void SyncNodeMoveStateToBlackboard();
	
	// 노드 이동에 대한 상태
	UPROPERTY(ReplicatedUsing = OnRep_NodeMoveState, VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Data", meta = (AllowPrivateAccess = true))
	ENodeMoveState nodeMoveState = ENodeMoveState::Idle;
	
	UFUNCTION()
	void OnRep_NodeMoveState();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Enemy|Data", meta = (AllowPrivateAccess = true))
	FName nodeMoveStateKeyName;
	
	// 월드에서 사용하는 캐싱된 맵 매니저 컴포넌트 
	UPROPERTY()
	TObjectPtr<AMetropiaBattleBoardMapManagerActor> cachedMapManagerComponent;
	
	// enemy Character가 사용하는 캐싱된 moverComponent 
	UPROPERTY()
	TObjectPtr<UMetropiaEnemyMapMoverComponent> cachedMoverComponent;
};
