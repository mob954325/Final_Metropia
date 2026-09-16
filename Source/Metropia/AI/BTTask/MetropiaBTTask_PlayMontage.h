#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "MetropiaBTTask_PlayMontage.generated.h"

/**
 * @brief 몽타주를 실행하는 태스크 클래스
 * @author 이성호
 * @details CombatComponent에서 지정한 몽타주를 실행합니다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_PlayMontage : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_PlayMontage();
	
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	
protected:
	void OnMontageEnd(UAnimMontage* monatage, bool bInterrupted);
	void ClearCachedData();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Montage")
	FGameplayTag TargetMontageTag;
	
	TWeakObjectPtr<UBehaviorTreeComponent> CachedOwnerComp;
	
	bool bTaskActive = false;
};