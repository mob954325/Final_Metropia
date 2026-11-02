/*
* [261102] 지연 발사음 C++ 처리 제거 (몽타주 노티파이로 이관, 발사음 ID는 베이스 FireSoundId 사용)
* @date 2026-11-02
*/
/*
* [261102] 샷건 고정 퍼짐 분리 이후에도 미니건의 기존 반동 분산 유지
* @date 2026-11-02
*/
/**
 * @class : 미니건 전용 원거리 공격 Ability ( KAN-782 )
 * @authors : 이창진
 * @details :
 * 		- UMetropiaShotgunRangedAttack을 그대로 쓰되(노티파이 1회당 NumOfSpawnedProjectiles발), 두 가지를 더한다.
 * 		- 스핀업: 계속 쏘면 공격 몽타주 재생률(=발사 속도)이 SpinUpStartRateScale배에서 SpinUpMaxRateScale배까지
 * 		  SpinUpTime초에 걸쳐 올라가고, 쏘지 않으면 SpinDownTime초에 걸쳐 다시 내려온다.
 * 		  기준 속도는 기존처럼 장착 무기의 카탈로그 AttackSpeed다.
 * 		- 좌/우 총구: 투사체를 한 발씩 번갈아 왼쪽/오른쪽 총구에서 내보낸다. 한 점에서 두 발이 나가
 * 		  트레이서 두 줄기가 겹쳐 보이던 것을 두 갈래로 벌린다. 퍼짐은 발마다 따로 뽑으므로 두 줄기가 같이 움직이지 않는다.
 * 		  NumOfSpawnedProjectiles를 1로 두면 노티파이마다 L/R/L/R 교차 사격이 된다.
 * @date 2026-09-28
 */

#pragma once

#include "CoreMinimal.h"
#include "MetropiaShotgunRangedAttack.h"
#include "MetropiaMinigunRangedAttack.generated.h"

UCLASS()
class METROPIA_API UMetropiaMinigunRangedAttack : public UMetropiaShotgunRangedAttack
{
	GENERATED_BODY()

public:
	UMetropiaMinigunRangedAttack();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

	// 현재 스핀 정도(0 = 막 쏘기 시작, 1 = 최대 속도). UI/사운드에서 회전 속도 표현에 쓸 수 있다.
	UFUNCTION(BlueprintPure, Category="Minigun")
	float GetSpinAlpha() const { return SpinAlpha; }

protected:
	virtual FRotator AdjustProjectileSpawnRotation(const FRotator& InRotation) override;
	virtual float GetAttackMontagePlayRate() const override;
	virtual FVector AdjustProjectileSpawnLocation(const FVector& InSocketLocation, const FRotator& InRotation) override;

	// 노티파이 1회에 모든 발을 한꺼번에 내보내지 않고, 첫 발만 바로 쏜 뒤 나머지를 발사 간격에 고르게 나눠 쏜다.
	// 두 발이 동시에 나가 "쌍으로" 보이던 것을 두루루루 한 발씩 나가는 리듬(L/R/L/R)으로 만든다. 탄은 노티파이당 1회 소모 그대로.
	virtual void HandleProjectileSpawnNotify() override;

	// 쏘기 시작할 때의 발사 속도 배율(카탈로그 AttackSpeed 기준).
	UPROPERTY(EditDefaultsOnly, Category="Minigun|SpinUp", meta=(ClampMin="0.05"))
	float SpinUpStartRateScale = 0.35f;

	// 최대로 돌았을 때의 발사 속도 배율.
	UPROPERTY(EditDefaultsOnly, Category="Minigun|SpinUp", meta=(ClampMin="0.05"))
	float SpinUpMaxRateScale = 1.8f;

	// 쏘기 시작해서 최대 속도까지 걸리는 시간(초).
	UPROPERTY(EditDefaultsOnly, Category="Minigun|SpinUp", meta=(ClampMin="0.01"))
	float SpinUpTime = 2.5f;

	// 사격을 멈춘 뒤 처음 속도로 돌아가는 데 걸리는 시간(초).
	UPROPERTY(EditDefaultsOnly, Category="Minigun|SpinUp", meta=(ClampMin="0.01"))
	float SpinDownTime = 1.2f;

	// 왼쪽/오른쪽 총구 사이 간격의 절반(cm). 발사 방향의 좌우로 이만큼씩 벌린다. 0이면 기존처럼 한 점에서 나간다.
	UPROPERTY(EditDefaultsOnly, Category="Minigun|Barrels", meta=(ClampMin="0.0"))
	float BarrelHalfSpacing = 8.0f;

private:
	// 지난 갱신 이후 흐른 시간만큼 스핀을 올리거나(쏘는 중) 내린다(쉬는 중).
	void UpdateSpin(bool bNowFiring);

	float SpinAlpha = 0.0f;
	double LastSpinUpdateTime = -1.0;
	bool bSpinFiring = false;

	// 다음 투사체를 내보낼 총구. 스폰할 때마다 왼쪽/오른쪽을 번갈아 쓴다.
	bool bNextBarrelRight = false;

	// 뒤늦게 나가는 발(2번째 이후)의 타이머. 어빌리티가 끝나면 남은 발은 버린다.
	TArray<FTimerHandle> DelayedShotTimers;
	void ClearDelayedShots();
};
