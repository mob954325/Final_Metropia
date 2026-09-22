#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaLensFlareTriggerActor.generated.h"

class UBoxComponent;
class UMetropiaLensFlareComponent;

UENUM(BlueprintType)
enum class EMetropiaLensFlareTriggerMode : uint8
{
	// 박스 안에 있는 적이 화면(NDC)에 처음 잡히는 순간, 그 적 자리에서 터진다.
	EnemiesInside	UMETA(DisplayName = "박스 안의 적이 화면에 잡히면"),

	// 플레이어가 박스에 들어오는 순간 터진다. 적을 봤는지와 무관하다.
	PlayerOverlap	UMETA(DisplayName = "플레이어가 박스에 들어오면"),
};

/**
 * @brief 원하는 자리에만 놓아 렌즈 플레어를 터뜨리는 트리거 박스.
 * @details 렌즈 플레어 컴포넌트가 레벨 전체의 적을 스스로 훑게 두면, 적이 몰려 나오는 구간에서
 *			연달아 터져 정신이 없다. 그래서 기본은 자동 감지를 끄고 이 액터를 배치해서 쓴다.
 *
 *			두 가지 모드가 있다.
 *			  EnemiesInside : 박스로 "이 구역의 적"을 표시한다. 그 적이 화면에 처음 잡힐 때 터진다.
 *							  적을 본 순간이라는 원래 연출 의도는 그대로 두면서 자리만 고를 수 있다.
 *			  PlayerOverlap : 플레이어가 박스에 들어오면 터진다. 언제 터질지 완전히 예측된다.
 *
 *			실제 재생은 플레이어의 UMetropiaLensFlareComponent가 한다. 이 액터는 시점만 정한다.
 */
UCLASS()
class METROPIA_API AMetropiaLensFlareTriggerActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaLensFlareTriggerActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LensFlare")
	EMetropiaLensFlareTriggerMode TriggerMode = EMetropiaLensFlareTriggerMode::EnemiesInside;

	// 한 번 터진 뒤에는 더 이상 반응하지 않는다. 끄면 조건이 맞을 때마다 다시 터진다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LensFlare")
	bool bTriggerOnce = true;

	// 이 박스에서 터지는 연출의 세기 배수. 구간마다 강약을 주고 싶을 때 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LensFlare", meta = (ClampMin = "0", ClampMax = "1"))
	float IntensityScale = 1.f;

	/**
	 * PlayerOverlap 모드에서 플레어가 뻗어 나올 자리. 비우면 이 박스 자신의 위치에서 나온다.
	 * 특정 몬스터를 지정하면 그 몬스터 쪽에서 빛이 오는 것처럼 보인다.
	 * EnemiesInside 모드에서는 쓰지 않는다(그때그때 잡힌 적 자리에서 나온다).
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "LensFlare")
	TObjectPtr<AActor> FlareOriginActor;

	// EnemiesInside 모드에서 박스 안을 들여다보는 주기(초).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LensFlare", meta = (ClampMin = "0.02"))
	float ScanInterval = 0.1f;

	// 이미 터뜨린 적을 다시 세지 않도록 컴포넌트의 "본 적" 기록을 공유할지.
	// 끄면 같은 적이 박스를 드나들 때마다 다시 터진다(bTriggerOnce가 꺼져 있을 때만 의미가 있다).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LensFlare")
	bool bShareSeenRecordWithComponent = true;

	UFUNCTION(BlueprintCallable, Category = "LensFlare")
	void ResetTrigger();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	// 박스 안의 적 중에 화면에 처음 잡힌 것이 있으면 터뜨린다.
	void ScanEnemiesInside();

	UMetropiaLensFlareComponent* GetLensFlare() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LensFlare", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> TriggerBox;

	bool bAlreadyTriggered = false;
};
