#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "TimerManager.h"
#include "MetropiaEnemyAIControllerBase.generated.h"

class AMetropiaCharacter;
class UAISenseConfig_Hearing;
class UAISenseConfig_Sight;
/**
 * @brief 적 ai controller
 * @authors 이성호
 * @details 적 기본 aicontroller 클래스
 *			260515 : AIPerception 컴포넌트를 이용해서 적 상태를 결정하도록 한다.
 *	
 */
UCLASS()
class METROPIA_API AMetropiaEnemyAIControllerBase : public AAIController
{
	GENERATED_BODY()
	
public:
	AMetropiaEnemyAIControllerBase();
	
	virtual void OnPossess(APawn* InPawn) override;	
	virtual void OnUnPossess() override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	TObjectPtr<UAIPerceptionComponent> Perception;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Data")
	TObjectPtr<UBehaviorTree> RunBTAsset;
	
	// 적이 추격할 목표 업데이트
	UFUNCTION()
	virtual void ProcessTargetUpdated(AActor* Actor, FAIStimulus Stimulus);

	// 적이 추격할 대상을 잃어버림
	UFUNCTION()
	void ProcessTargetForgotten(AActor* Actor);
	
	FName GetPlayerKeyName() const;
	void StopAILogic();
	
	bool RunBehaviorTreeAsset();
	void ReevaluateSight();

protected:
	UFUNCTION(BlueprintCallable)
	void SetState(EEnemyState NewState);

	virtual bool ShouldRunBehaviorTreeOnPossess() const;
	
	void InitializeSence(APawn* InPawn);
	void InitializePerceptionDelegate();
	
private:
	void SetBlackBoardValue(AMetropiaCharacter* player) const;
	FTimerHandle PlayerSearchTimer;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Enemy|Data", meta = (AllowPrivateAccess = true))
	FName playerKeyName = "Player";
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Enemy|Data", meta = (AllowPrivateAccess = true))
	FName targetPositionKeyName = "TargetPosition";
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Enemy|Data", meta = (AllowPrivateAccess = true))
	FName stateStateKeyName = "State";
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Enemy|Data", meta = (AllowPrivateAccess = true))
	FName distanceKeyName = "Distance";
	
	UAISenseConfig_Sight* sight; 
	// UAISenseConfig_Hearing* hear;
	
	// 빙의시 behavior tree를 바로 실행할 껀지 여부
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Enemy|Data", meta = (AllowPrivateAccess = true))
	bool bShouldRunBehaviorTreeOnPossess = true;
};
