#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameFramework/Actor.h"
#include "MetropiaMagneticFieldActor.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;

UENUM(BlueprintType)
enum class EZoneState : uint8
{
	Waiting,		// 대기
	Shrinking,		// 축소
	Finished		// 모든 페이즈 완료
};

/**
 * @brief 자기장 엑터로, 범위와 플레이어 거리를 계산해서 범위 밖에 있으면 데미지를 준다.
 * @authors 이성호
 * @details CurrentTarget과 Raidius는 안전 범위를 나타내는 값이다.
 *			이 클래스는 안전 범위 밖에 있으면 대미지를 준다.
 *			코드에서 사용한 값은 메쉬의 크기를 고려하지 않아서 블루프린트에서 따로 계산해야한다.
 */
UCLASS()
class METROPIA_API AMetropiaMagneticFieldActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaMagneticFieldActor();
	
	virtual void Tick(float DeltaTime) override;
	
	// 현재 자기장
	UPROPERTY(ReplicatedUsing = OnRep_CurrentCenter, BlueprintReadOnly, Category = "Zone")
	FVector CurrentCenter;

	UFUNCTION()
	void OnRep_CurrentCenter();
	
	UPROPERTY(ReplicatedUsing = OnRep_CurrnetRadius, BlueprintReadOnly, Category = "Zone")
	float CurrentRadius;
	
	UFUNCTION()
	void OnRep_CurrnetRadius();

	// 다음 자기장
	FVector StartCenter;
	float StartRadius;

	FVector TargetCenter;
	float TargetRadius;

	// note : 이거 데이터 에셋으로 뺄 수 있을 거 같음.
	// 페이즈 데이터
	UPROPERTY(EditAnywhere, Category = "Zone")
	TArray<float> RadiusList;

	UPROPERTY(EditAnywhere, Category = "Zone")
	TArray<float> WaitTimeList;

	UPROPERTY(EditAnywhere, Category = "Zone")
	TArray<float> ShrinkTimeList;

	UPROPERTY(EditAnywhere, Category = "Zone")
	TArray<float> DamageList;

	UPROPERTY(EditAnywhere, Category = "Zone")
	float DamageCheckInterval = 1.0f;

	int32 PhaseIndex = 0;
	float PhaseElapsedTime = 0.0f;
	
	EZoneState ZoneState = EZoneState::Waiting;
	
	// 매 초마다 데미지 입는 effect
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UGameplayEffect> MagneticDamageEffectClass;

	FTimerHandle DamageTimerHandle;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	void StartPhase();
	void StartShrink();
	void FinishShrink();

	void CalculateNextZone();
	void UpdateShrink(float DeltaTime);

	void CheckPlayersOutsideZone();
	void SetMagneticDamage(AActor* actor);
	void RemoveMagneticDamage(AActor* actor);
	bool IsOutsideZone(const FVector& ActorLocation) const;

	// 적용된 대미지 핸들 저장 값
	TMap<TWeakObjectPtr<UAbilitySystemComponent>, FActiveGameplayEffectHandle> MagneticDamageEffectHandles;
};
