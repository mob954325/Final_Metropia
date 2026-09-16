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
	
	// 한 번 맞을 때 빼앗는 탄약 수. 탄창에서 먼저 빼고 모자라면 예비 탄약에서 뺀다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Attack", meta=(ClampMin="1"))
	int32 TargetAmmoCount = 3;

	// [260910] KAN-611로 인벤토리 총알 아이템이 사라지면서 AmmunitionRootTag를 걷어냈다.
	// 탄약은 무기 안에만 있으므로, 훔칠 대상은 장착 무기 하나로 정해진다.
};
