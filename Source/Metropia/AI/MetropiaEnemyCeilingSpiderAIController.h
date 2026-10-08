#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyAIControllerBase.h"
#include "MetropiaEnemyCeilingSpiderAIController.generated.h"

class AMetropiaCharacter;

/**
 * @brief CeilingSpider가 사용하는 aicontroller
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaEnemyCeilingSpiderAIController : public AMetropiaEnemyAIControllerBase
{
	GENERATED_BODY()

public:
	AMetropiaEnemyCeilingSpiderAIController();

	virtual void Tick(float DeltaSeconds) override;
	bool ActivateSpiderTarget(AMetropiaCharacter* Player);
	bool ResumeChaseAfterHit();

protected:
	virtual bool ShouldRunBehaviorTreeOnPossess() const override;
	virtual void ProcessTargetUpdated(AActor* Actor, FAIStimulus Stimulus) override;

private:
	TWeakObjectPtr<AMetropiaCharacter> ChasingPlayer;
	bool bHasActivated = false;
	bool bStoppedForPlayerDeath = false;
};