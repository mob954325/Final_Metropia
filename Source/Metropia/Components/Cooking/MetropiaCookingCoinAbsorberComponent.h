#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaCookingCoinAbsorberComponent.generated.h"

class UMetropiaCookingCoinRewardComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCookingCoinAbsorbed, int32, PaidAmount);

UCLASS(ClassGroup=(Cooking), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCookingCoinAbsorberComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UMetropiaCookingCoinAbsorberComponent();

	/** 플레이어 로컬 좌표 기준 코인의 흡수 도착 위치다. 단위는 cm이며 플레이어의 회전과 스케일도 반영한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinAbsorption")
	FVector AttractionOffset = FVector(0.f, 0.f, 20.f);

	/** 코인마다 도착 시 호출한다. PaidAmount는 해당 주문의 첫 코인에서는 실제 지급액이고 나머지 코인에서는 0이다. */
	UPROPERTY(BlueprintAssignable, Category="Cooking|CoinAbsorption")
	FOnCookingCoinAbsorbed OnCoinAbsorbed;

	/** 현재 플레이어의 위치와 방향을 반영한 월드 좌표의 흡수 도착 위치다. */
	UFUNCTION(BlueprintPure, Category="Cooking|CoinAbsorption")
	FVector GetAttractionLocation() const;

	// 코인의 도착을 보상 관리자에 알리고 이번 도착에서 실제 지급된 금액을 반환한다.
	int32 ReceiveCoin(UMetropiaCookingCoinRewardComponent* RewardComponent, const FGuid& RewardId);
};
