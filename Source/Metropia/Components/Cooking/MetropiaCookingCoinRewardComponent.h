#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaCookingCoinRewardComponent.generated.h"

class AMetropiaCookingRewardCoin;

UCLASS(ClassGroup=(Cooking), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCookingCoinRewardComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UMetropiaCookingCoinRewardComponent();

	/** 판매가를 주문별로 보관하고 첫 코인 흡수 시 전액을 한 번 지급한다. 생성된 코인이 없으면 즉시 지급하며 반환값은 실제 생성 개수다. */
	UFUNCTION(BlueprintCallable, Category="Cooking|CoinReward")
	int32 SpawnSaleReward(int32 SalePrice, int32 CoinCount, FVector Origin, AActor* AttractionTarget);

	/** 아직 흡수되지 않은 확정 보상을 모두 정산한다. 영업 종료와 레벨 이탈 전에 호출한다. */
	UFUNCTION(BlueprintCallable, Category="Cooking|CoinReward")
	void FlushPendingRewards();

	/** 흡수 대기 중인 판매 보상의 합계이며 기존 소지금에는 아직 포함되지 않은 금액이다. */
	UFUNCTION(BlueprintPure, Category="Cooking|CoinReward")
	int32 GetPendingRewardMoney() const;

	/** 분출에 사용할 코인 클래스다. 자식 블루프린트로 모양과 이동을 편집하며 비워 두면 즉시 지급한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward")
	TSubclassOf<AMetropiaCookingRewardCoin> CoinClass;

	/** 코인 생성 위치를 나선형으로 분산하는 간격이다. 단위는 cm이며 클수록 넓게 퍼져 생성된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward", meta=(ClampMin="0"))
	float SpawnSpacing = 24.f;

	// 첫 흡수 시 판매가를 지급한다. 흡수 전 코인이 제거되면 남은 수를 줄이고 모두 제거될 때만 예외 정산한다.
	int32 SettleCoinReward(const FGuid& RewardId, bool bAbsorbed);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	int32 CreditMoney(int32 Amount);

	/** 주문별 확정 판매가다. 첫 코인 흡수 또는 예외 정산 시 제거하여 중복 지급을 방지한다. */
	UPROPERTY(Transient)
	TMap<FGuid, int32> PendingRewards;

	/** 아직 지급하지 않은 주문의 남은 코인 수다. 일부 코인이 제거되어도 살아 있는 코인의 첫 흡수를 기다린다. */
	UPROPERTY(Transient)
	TMap<FGuid, int32> PendingCoinCounts;
};
