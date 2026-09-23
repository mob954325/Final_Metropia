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

#if WITH_EDITOR
	// 인풋 목록에 한 줄 추가한다. 에디터 스크립트 전용. ( KAN-729/KAN-743 )
	// FMetropiaInputAction의 필드가 전부 EditDefaultsOnly라 파이썬에서 인스턴스에 못 쓴다.
	// UMetropiaCombatComponent::AddAttackMontageEntry와 같은 이유, 같은 해법이다.
	// 같은 태그가 이미 있으면 아무것도 하지 않고 false를 돌려준다.
	bool AddInputActionEntry(const FGameplayTag& InputTag, const UInputAction* InputAction);
#endif

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FMetropiaInputAction> InputActions;
};
