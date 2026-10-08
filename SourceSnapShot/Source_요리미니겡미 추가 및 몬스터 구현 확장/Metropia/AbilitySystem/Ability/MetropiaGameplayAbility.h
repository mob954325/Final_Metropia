/**
 * @class : Ability에서 Base Class가 되는 UMetropiaGameplayAbility 클래스입니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayTagContainer.h"
#include "MetropiaGameplayAbility.generated.h"

class UInv_InventoryComponent;

UCLASS()
class METROPIA_API UMetropiaGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category="Input")
	FGameplayTag StartupInputTag;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	int32 InputActivationPriority = 0;

	UInv_InventoryComponent* GetOwnerInventoryComponent() const;

	// 캐스팅형 어빌리티(재장전, 주사기 등)가 공유하는 진행률/잔여시간 계산.
	static float CalculateProcessPercent(float Duration, float ElapsedTime);
	static int32 CalculateProcessRemainingSeconds(float Duration, float ElapsedTime);

protected:
	UInv_InventoryComponent* GetOwnerInventoryComponentFromActorInfo(const FGameplayAbilityActorInfo* ActorInfo) const;
};
