#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MetropiaCustomerAIController.generated.h"

/**
 * @brief AMetropiaCookingCustomerCharacter가 사용할 aicontroller
 * @author 이성호
 * @details navmesh를 이용한 이동 로직만 있다. 별도 Behavior tree는 사용하지않는다.
 */
UCLASS()
class METROPIA_API AMetropiaCustomerAIController : public AAIController
{
	GENERATED_BODY()
	
public:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	
	UFUNCTION(BlueprintCallable, Category = "Cooking|Customer")
	void MoveToTable();
	
	UFUNCTION(BlueprintCallable, Category = "Cooking|Customer")
	void MoveToSpawnPoint();
	
protected:
	UFUNCTION()	
	void HandleMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cooking|Customer")
	float AcceptRaidus = 5.f;
	
};
