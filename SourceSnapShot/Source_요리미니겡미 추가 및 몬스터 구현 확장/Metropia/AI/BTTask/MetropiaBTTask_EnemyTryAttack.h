#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MetropiaBTTask_ActivateAbility.h"
#include "MetropiaBTTask_EnemyTryAttack.generated.h"

/**
 * @brief 적 캐릭터 공격 시도하는 task class
 * @author 이성호
 * @details ActivateAbility 베이스의 공용 수명주기(ASC/핸들 캐싱, 종료/Abort 처리)를 그대로 사용한다.
 *			공격 어빌리티 조회(ResolveAbilityHandle), 타겟 확인(CanActivate),
 *			사거리·쿨다운 검사와 lastAttackTime 갱신을 포함한 활성화(ActivateAbility)만 재정의한다.
 */
UCLASS()
class METROPIA_API UMetropiaBTTask_EnemyTryAttack : public UMetropiaBTTask_ActivateAbility
{
	GENERATED_BODY()
public:
	UMetropiaBTTask_EnemyTryAttack();

protected:	
	virtual bool CanActivate() override;	
	virtual bool ActivateAbility() override;
	virtual void ResetTaskState() override;

protected:
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector targetActorKey;

private:
	TWeakObjectPtr<AActor> cachedTargetActor; // CanActivate에서 확인한 공격 대상. ActivateAbility에서 사용한다.
};
