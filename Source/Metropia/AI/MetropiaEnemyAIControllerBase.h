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

	// 풀로 되돌아가거나 다시 꺼낼 때 호출한다. 이동/타이머/비헤이비어 트리를 멈추고 블랙보드를 처음 값으로 되돌린다.
	// 다시 시작하는 것은 호출자의 몫이다(스포너가 RunBehaviorTreeAsset을 부른다). ( 261022 )
	void ResetForReuse();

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
