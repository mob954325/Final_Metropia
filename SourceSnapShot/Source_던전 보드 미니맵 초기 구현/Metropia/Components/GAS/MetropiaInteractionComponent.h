/**
 * @class : 캐릭터의 상호작용 몽타주 데이터를 관리하는 컴포넌트입니다
 * @details :
 *			상호작용 단계 태그로 Start / Loop / End 몽타주와 소켓 위치를 찾아줍니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Metropia/Interaction/MetropiaInteractableInterface.h"
#include "MetropiaInteractionComponent.generated.h"

UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaInteractionComponent();

	// 이 캐릭터가 가진 상호작용 몽타주 목록을 반환합니다
	TArray<FInteractionMontageContainer> GetInteractionMontages() const;

	// 상호작용 태그에 맞는 몽타주 데이터를 찾습니다
	FInteractionMontageContainer GetInteractionMontageByTag(const FGameplayTag& InteractionTag) const;

	// 상호작용 태그에 연결된 소켓의 월드 위치를 반환합니다
	FVector GetInteractionSocketLocation(const FGameplayTag& InteractionTag) const;

protected:
	// 상호작용 단계별 몽타주 데이터 목록입니다
	// Start / Loop / End 몽타주와 필요한 소켓 태그를 BP에서 지정합니다
	UPROPERTY(EditAnywhere, Category="Interaction")
	TArray<FInteractionMontageContainer> InteractionMontages;
};
