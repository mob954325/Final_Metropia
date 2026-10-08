/**
 * @class : 인풋 데이터를 정의하는 클래스입니다
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "MetropiaInputConfig.generated.h"

USTRUCT(BlueprintType)
struct FMetropiaInputAction
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly)
	const class UInputAction* InputAction = nullptr;

	UPROPERTY(EditDefaultsOnly)
	FGameplayTag InputTag = FGameplayTag();
};

UCLASS()
class METROPIA_API UMetropiaInputConfig : public UDataAsset
{
	GENERATED_BODY()
public:
	const UInputAction* FindInputActionForTag(const FGameplayTag& InputTag, bool bLogNotFound = false) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FMetropiaInputAction> InputActions;
};
