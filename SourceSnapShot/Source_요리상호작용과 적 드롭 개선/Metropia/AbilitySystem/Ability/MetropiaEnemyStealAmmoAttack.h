#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyMeleeAttack.h"
#include "MetropiaEnemyStealAmmoAttack.generated.h"

/**
 * @brief 피격 당안 엑터의 인벤토리의 원거리 무기 탄약을 제거하는 공격 게임 어빌리티 입니다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaEnemyStealAmmoAttack : public UMetropiaEnemyMeleeAttack
{
	GENERATED_BODY()

protected:
	virtual void OnAttackToActor(AActor* TargetActor) override;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Attack", meta=(ClampMin="1"))
	int32 TargetAmmoCount = 3;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Attack", meta=(ClampMin="1"))
	FGameplayTag AmmunitionRootTag;
};
