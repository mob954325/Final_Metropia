#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "MetropiaEnemyWildBoar.generated.h"

class UBoxComponent;
class UDecalComponent;
class UMaterialInterface;
/**
 * @brief wildBoar가 사용하는 캐릭터 클래스
 * @author 이성호
 * @details 돌진 전 예고선(직사각형 데칼)은 DashDelay 태스크가 시작/종료한다.
 *			예고선은 RushDelay 동안 돼지 정면으로 목표 길이까지 늘어난다.
 */
UCLASS()
class METROPIA_API AMetropiaEnemyWildBoar : public AMetropiaEnemyCharacterBase
{
	GENERATED_BODY()
public:
	AMetropiaEnemyWildBoar();
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 돌진 예고선을 Duration초 동안 Length까지 늘리며 표시한다. 서버에서만 호출한다.
	void StartRushWarning(const FVector& Direction, float Length, float Duration);
	void StopRushWarning();

	float GetRushDelay() const { return RushDelay; }

	// 이번 돌진에서 이미 플레이어에게 대미지를 줬는지
	bool HasRushHitApplied() const { return bRushHitApplied; }

	UFUNCTION()
	void StartRush();
	
	UFUNCTION()
	void StopRush();
	
	UFUNCTION()
	void OnRushBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
							   const FHitResult& SweepResult);

protected:
	// 풀로 돌아갈 때 돌진 예고선과 돌진 판정을 정리하고, 다시 나올 때 판정을 끈 상태로 시작한다. ( 261022 )
	virtual void OnEnterPool() override;
	virtual void OnResetForReuse() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Enemy|WildBoar")
	TObjectPtr<UBoxComponent> RushBoxComponent; // 돌진할 때 사용하는 박스 컴포넌트
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar")
	float RushSpeed = 1000.f; // 돌진 시 속도
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar")
	float RushKnockBackPower = 3000.f; // 돌진 시 속도

	// 돌진 시작 시 재생할 프로젝트 SFX ID. None이면 재생하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar|Sound")
	FName RushStartSoundId = NAME_None;

	// 돌진 예고선이 표시되는 시간(돌진 전 대기 시간). 0이면 예고 없이 바로 돌진한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar|Rush Warning", meta=(ClampMin="0.0"))
	float RushDelay = 1.f;

	// 예고선 머티리얼. UV 규칙은 M_RushWarningLine 참고 (U=길이, V=폭)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar|Rush Warning")
	TObjectPtr<UMaterialInterface> RushWarningMaterial = nullptr;

	// 예고선 폭
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar|Rush Warning", meta=(ClampMin="1.0"))
	float RushWarningWidth = 150.f;

	// 예고가 시작될 때의 길이 (이후 목표 길이까지 늘어난다)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar|Rush Warning", meta=(ClampMin="0.0"))
	float RushWarningStartLength = 50.f;

	// 데칼 투영 깊이
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar|Rush Warning", meta=(ClampMin="1.0"))
	float RushWarningProjectionDepth = 512.f;

private:
	void UpdateRushWarning();
	void ClearRushWarning();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastStartRushWarning(const FVector& GroundStart, const FVector& Direction, float Length, float Duration, float ServerStartTime);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastStopRushWarning();

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> RushWarningDecal = nullptr;

	// 이번 돌진에서 이미 플레이어에게 대미지를 줬는지. StartRush에서 초기화한다. (서버 전용)
	bool bRushHitApplied = false;

	FTimerHandle RushWarningTimerHandle;
	FVector RushWarningOrigin = FVector::ZeroVector;
	FVector RushWarningDirection = FVector::ForwardVector;
	float RushWarningTargetLength = 0.f;
	float RushWarningStartServerTime = 0.f;
	float RushWarningDuration = 0.f;
};