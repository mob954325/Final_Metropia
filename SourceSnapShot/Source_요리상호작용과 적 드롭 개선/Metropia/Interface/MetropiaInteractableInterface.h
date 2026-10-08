/**
 * @class : 상호작용 관련 로직을 인터페이스로 분리해둡니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "MetropiaInteractableInterface.generated.h"

class UAnimMontage;
class USoundBase;

/**
 * @brief : 상호작용용 몽타주 실행 데이터를 한 묶음으로 보관하는 구조체
 * @details :
 *				Ability는 이 구조체를 받아 어떤 몽타주를 재생할지 결정합니다
 *				태그, 소켓, 사운드를 같이 묶어두면 Start / Loop / End 단계별 데이터를 같은 형식으로 다룰 수 있습니다
*/
USTRUCT(BlueprintType)
struct FInteractionMontageContainer
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	UAnimMontage* Montage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag InteractionTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag InteractionSocketTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	USoundBase* InteractionSound = nullptr;

};

/**
 * @brief : 상호작용 데이터를 꺼내오기 위한 인터페이스
 * @details :
 *				- 상호작용 Ability는 이 인터페이스만 알고 동작합니다
 *				- 지금은 캐릭터가 이 인터페이스를 구현해서 플레이어용 상호작용 몽타주를 제공합니다
*/
UINTERFACE(MinimalAPI)
class UMetropiaInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

class METROPIA_API IMetropiaInteractableInterface
{
	GENERATED_BODY()

public:
	// 구현체가 보유한 모든 상호작용 몽타주 목록을 반환
	//주로 디버깅이나 전체 목록 조회가 필요할 때 사용할 수 있도록 열어둔 함수
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	TArray<FInteractionMontageContainer> GetInteractionMontages();

	// 전달받은 태그에 대응하는 상호작용 몽타주 데이터 검색
	// Start / Loop / End 같은 단계별 태그를 기준으로 정확한 몽타주를 고르기 위해 사용
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	FInteractionMontageContainer GetInteractionMontageByTag(const FGameplayTag& InteractionTag);

	// 상호작용 단계에 연결된 소켓 위치를 반환
	//현재는 상호작용 몽타주 컨테이너가 들고 있는 소켓 태그를 통해 실제 위치를 계산
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	FVector GetInteractionSocketLocation(const FGameplayTag& InteractionTag);
};
