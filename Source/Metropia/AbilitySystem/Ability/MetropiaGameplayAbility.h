/**
 * @class : Ability에서 Base Class가 되는 UMetropiaGameplayAbility 클래스입니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "MetropiaGameplayAbility.generated.h"

class UInv_InventoryComponent;

// 이 태그가 ASC에 붙어 있는 동안은 어떤 어빌리티도 켜지지 않는다. 계단 순간이동처럼 연출 중 조작을 막을 때 쓴다. ( KAN-904 )
METROPIA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_AbilityLocked);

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

	// 입력이든 코드 호출이든 모든 발동이 여기를 지난다. State.AbilityLocked가 붙어 있으면 막는다. ( KAN-904 )
	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	// 캐스팅형 어빌리티(재장전, 주사기 등)가 공유하는 진행률/잔여시간 계산.
	static float CalculateProcessPercent(float Duration, float ElapsedTime);
	static int32 CalculateProcessRemainingSeconds(float Duration, float ElapsedTime);

protected:
	UInv_InventoryComponent* GetOwnerInventoryComponentFromActorInfo(const FGameplayAbilityActorInfo* ActorInfo) const;
};
