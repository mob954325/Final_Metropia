#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTService_SetMoveDelay.generated.h"

/**
 * @brief 움직임 타이머의 딜레이 값을 설정하는 Service 클래스
 * @author 이성호
 * @details Key값은 성공 여부 bool값으로 한다.
 */
UCLASS()
class METROPIA_API UMetropiaBTService_SetMoveDelay : public UBTService
{
	GENERATED_BODY()
public:
	UMetropiaBTService_SetMoveDelay();
	
protected:
	virtual void OnBecomeRelevant(
		UBehaviorTreeComponent& OwnerComp,
		uint8* NodeMemory
	) override;
	
	UPROPERTY(EditAnywhere, Category = "Stat")
	int minMoveDelay = 0;
	
	UPROPERTY(EditAnywhere, Category = "Stat")
	int maxMoveDelay = 0;
};

