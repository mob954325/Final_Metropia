#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Curves/CurveFloat.h"
#include "MetropiaCookingRewardCoin.generated.h"

class UStaticMeshComponent;
class UMetropiaCookingCoinRewardComponent;
class UMetropiaCookingCoinAbsorberComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCookingRewardCoinAbsorbed, int32, Value);

UENUM(BlueprintType)
enum class EMetropiaCookingRewardCoinState : uint8
{
	Falling,
	Waiting,
	Attracting,
	Collected
};

UCLASS(Blueprintable)
class METROPIA_API AMetropiaCookingRewardCoin : public AActor
{
	GENERATED_BODY()
public:
	AMetropiaCookingRewardCoin();
	virtual void Tick(float DeltaSeconds) override;

	/** 코인의 표시와 카오스 물리 충돌을 담당하는 메시 컴포넌트다. 메시, 머티리얼, 크기와 물리 감쇠를 편집할 수 있다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|CoinReward")
	TObjectPtr<UStaticMeshComponent> CoinMesh;

	/** 이 코인의 도착으로 실제 지급된 금액이다. 첫 도착에서는 주문 판매가 전액이고 나머지 코인에서는 0이며 도착 전에 항상 0이다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|CoinReward")
	int32 Value = 0;

	// 보상 발급 직후, 생성 완료 전에 수집 대상과 정산 식별자를 설정한다.
	void InitializeReward(UMetropiaCookingCoinRewardComponent* Component, const FGuid& InRewardId,
		UMetropiaCookingCoinAbsorberComponent* Target);

	// 흡수 전에 제거된 코인을 한 번만 통지한다. 생성 실패와 종료 콜백 양쪽에서 호출할 수 있다.
	void ReleaseUnabsorbedReward();

	/** 현재 진행 상태다. 바닥 충돌 모드에서는 낙하 후 대기하고, 시간 모드에서는 낙하에서 바로 베지어 흡수로 전환한다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|CoinReward")
	EMetropiaCookingRewardCoinState State = EMetropiaCookingRewardCoinState::Falling;

	/** 분출 시 수평 속도의 기준값이며 단위는 cm/s다. 방향은 무작위이며 실제 속도는 기준값의 60~100%로 적용된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Launch", meta=(ClampMin="0"))
	float HorizontalSpeed = 180.f;

	/** 분출 시 위쪽 속도의 기준값이며 단위는 cm/s다. 실제 속도는 기준값의 85~115%로 적용된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Launch", meta=(ClampMin="0"))
	float UpwardSpeed = 420.f;

	/** 켜면 바닥 충돌 후 GroundDelay를 기다리고, 끄면 생성 후 AirborneDuration이 지나면 충돌 없이 흡수한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction")
	bool bRequireGroundContact = true;

	/** 바닥 충돌을 요구하지 않을 때 생성부터 흡수 시작까지 물리 이동을 유지하는 시간이다. 단위는 초이며 0이면 첫 틱에 흡수한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction", meta=(ClampMin="0", Units="s", EditCondition="!bRequireGroundContact"))
	float AirborneDuration = 0.5f;

	/** 첫 번째 유효한 바닥 충돌부터 흡수 시작까지 기다리는 시간이다. 단위는 초이며 대기 중에도 물리 시뮬레이션을 유지한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction", meta=(ClampMin="0", EditCondition="bRequireGroundContact"))
	float GroundDelay = 0.3f;

	/** 베지어 경로를 따라 수집 대상에게 이동하는 시간이다. 단위는 초이며 값이 작을수록 빨리 흡수된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction", meta=(ClampMin="0.01"))
	float AttractionDuration = 0.7f;

	/** 출발점과 최초 도착점의 중간 위치에서 베지어 제어점을 위로 올리는 거리다. 단위는 cm이며 실제 경로의 최고 높이와는 다르다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction", meta=(ClampMin="0"))
	float ArcHeight = 150.f;

	/** 베지어 제어점을 경로의 옆으로 이동시키는 거리다. 단위는 cm이며 좌우 방향은 코인마다 무작위로 정해진다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction", meta=(ClampMin="0"))
	float ArcSideways = 90.f;

	/** 물리 분출 시 X, Y, Z축의 초기 각속도다. 단위는 도/초이며 Y축 회전 방향은 코인마다 무작위로 반전된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Launch")
	FVector LaunchAngularVelocity = FVector(180.f, 300.f, 120.f);

	/** 흡수 중 코인의 로컬 피치, 요, 롤 회전 속도다. 단위는 도/초이며 모두 0이면 추가로 회전하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction")
	FRotator AttractionRotationRate = FRotator(0.f, 720.f, 360.f);

	/** 흡수 시간 진행률을 이동 진행률로 변환한다. X축과 Y축은 0~1이며 기울기로 속도를 조절한다. 비어 있으면 AttractionEaseExponent를 사용하고 흡수 종료 시에는 목적지에 도착한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction")
	FRuntimeFloatCurve AttractionProgressCurve;

	/** 흡수 진행률 곡선이 비어 있을 때 적용할 지수다. 1이면 곡선 매개변수가 일정하게 증가하며 값이 클수록 초반이 느리고 후반이 빠르다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction", meta=(ClampMin="1", UIMax="5"))
	float AttractionEaseExponent = 2.f;

	/** 흡수 시작 전 크기에 대한 도착 시 크기의 비율이다. 0이면 완전히 축소되고 1이면 크기를 유지하며 도착 시 코인은 제거된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Attraction", meta=(ClampMin="0", ClampMax="1"))
	float ArrivalScaleRatio = 0.15f;

	/** 바닥으로 인정할 충돌면 법선의 최소 Z값이다. 값이 클수록 평평한 면만 인정하며 1이면 수평면, 0이면 수직면까지 포함한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CoinReward|Collision", meta=(ClampMin="0", ClampMax="1"))
	float MinimumGroundNormalZ = 0.5f;

	// 코인 블루프린트에서 착지 이펙트나 소리를 연결한다.
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|CoinReward|Events")
	void OnGroundContact(const FHitResult& Hit);

	// 물리에서 베지어 이동으로 전환된 직후 호출한다.
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|CoinReward|Events")
	void OnAttractionStarted();

	// 코인이 도착한 뒤 제거하기 전에 호출한다. 실제 지급액은 첫 코인만 전액이고 나머지는 0이다.
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|CoinReward|Events")
	void OnCollectionCompleted(int32 CollectedValue);

	/** 코인마다 흡수 완료 시 제거 전에 발생한다. 첫 코인은 실제 지급액을, 나머지 코인은 0을 전달한다. */
	UPROPERTY(BlueprintAssignable, Category="Cooking|CoinReward")
	FOnCookingRewardCoinAbsorbed OnAbsorbed;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
		FVector NormalImpulse, const FHitResult& Hit);

	/** 확정 보상을 보관하는 게임모드의 컴포넌트다. 손님을 직접 참조하지 않는다. */
	UPROPERTY(Transient)
	TWeakObjectPtr<UMetropiaCookingCoinRewardComponent> RewardComponent;

	/** 흡수 도착 위치와 도착 이벤트를 제공하는 플레이어 컴포넌트다. 제거되면 연출을 종료한다. */
	UPROPERTY(Transient)
	TWeakObjectPtr<UMetropiaCookingCoinAbsorberComponent> Absorber;

	/** 동일 주문에서 생성된 코인들이 공유하는 보상 식별자다. 첫 도착 시 이 주문의 보상을 한 번만 지급한다. */
	UPROPERTY(Transient)
	FGuid RewardId;

	// 도착과 제거 통지가 중복되어 같은 코인을 두 번 처리하지 않도록 한다.
	bool bRewardResolved = false;

	float Elapsed = 0.f;
	float SideSign = 1.f;
	FVector StartLocation = FVector::ZeroVector;
	FVector ControlLocation = FVector::ZeroVector;
	FVector InitialScale = FVector::OneVector;
};
