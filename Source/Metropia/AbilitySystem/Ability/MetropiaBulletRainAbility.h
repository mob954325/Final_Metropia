#pragma once

#include "CoreMinimal.h"
#include "Metropia/AbilitySystem/Ability/MetropiaDamageGameplayAbility.h"
#include "MetropiaBulletRainAbility.generated.h"

class AMetropiaBulletRainField;
class AMetropiaGroundTargetIndicator;

/**
 * @brief 바닥에 원형 범위를 찍고 하늘로 쏜 뒤 그 범위에 탄막을 떨어뜨리는 스킬. ( KAN-720 )
 * @authors : 이창진
 *
 * @details 이 클래스는 단계 진행만 맡는다. 원 표시는 AMetropiaGroundTargetIndicator가,
 *          탄막과 피해는 AMetropiaBulletRainField가 맡는다.
 *
 *          확정 입력을 GAS의 Confirm/Cancel로 받는 이유가 있다. UAbilityTask_WaitInputPress는
 *          "어빌리티를 켠 입력"(여기서는 2번 키)의 눌림만 기다린다. 좌클릭은 그 경로로 오지
 *          않는다. 대신 UMetropiaAbilityInputComponent가 State.SkillTargeting이 붙어 있는 동안
 *          좌클릭을 LocalInputConfirm으로, 우클릭을 LocalInputCancel로 돌려준다. 그러면 타게팅
 *          중에 총이 발사되는 것도 같이 막힌다.
 */
UCLASS()
class METROPIA_API UMetropiaBulletRainAbility : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaBulletRainAbility();

	/**
	 * 커서 위치를 사거리 안으로 자른다. 방향은 유지한다.
	 * 높이는 찍은 자리를 그대로 쓴다. 바꾸면 경사에서 원이 공중에 뜬다.
	 */
	static FVector ClampTargetLocation(const FVector& Origin, const FVector& Cursor, float MaxDistance);

	/**
	 * 지시자 갱신 간격을 타이머가 실제로 도는 값으로 맞춘다.
	 *
	 * FTimerManager::SetTimer는 간격이 0 이하면 타이머를 만들지 않고 핸들을 무효화한다.
	 * "0이면 매 틱"은 SetTimerForNextTick 이야기지 SetTimer 이야기가 아니다.
	 * 여기를 거치지 않으면 지시자가 스폰된 자리(월드 원점)에 그대로 멈춘다.
	 */
	static float ResolveIndicatorUpdateInterval(float DesiredInterval);

	/**
	 * 하늘 사격 한 발 사이의 간격(초). 시전 시간을 발수로 나눈다.
	 * 발수나 시전 시간이 0 이하면 0을 돌려준다(사격 연출 없음).
	 * 시전 시간을 줄이면 발사도 같이 촘촘해진다. 두 값을 따로 맞출 필요가 없다.
	 */
	static float ComputeSkyShotInterval(float InCastDuration, int32 ShotCount);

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

protected:
	// 원 반지름(cm).
	UPROPERTY(EditDefaultsOnly, Category="BulletRain", meta=(ClampMin="1.0"))
	float TargetRadius = 400.f;

	// 캐릭터에서 찍을 수 있는 최대 거리(cm). 넘으면 방향을 유지한 채 잘린다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain", meta=(ClampMin="1.0"))
	float MaxTargetDistance = 1500.f;

	// 타게팅·시전 중 상체가 트는 각도(도, 양수가 위). ( KAN-720 QA에서 부호가 뒤집혔다 )
	UPROPERTY(EditDefaultsOnly, Category="BulletRain")
	float SkyAimPitch = 55.f;

	// 하늘로 몇 발 쏘는 시늉을 하는지. 0이면 연출 없이 가만히 있는다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|Cast", meta=(ClampMin="0", ClampMax="20"))
	int32 SkyShotCount = 5;

	// 한 발당 상체가 위로 젖혀지는 각도.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|Cast", meta=(ClampMin="0.0"))
	float SkyShotRecoilPitch = 10.f;

	// 한 발당 좌우로 흔들리는 폭. 매 발 부호가 바뀌어 지터처럼 보인다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|Cast", meta=(ClampMin="0.0"))
	float SkyShotRecoilYaw = 4.f;

	// 총구 화염. 등록이 안 돼 있으면 반동만 나온다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|Cast", meta=(Categories="Niagara"))
	FGameplayTag MuzzleNiagaraTag;

	// 총구 위치를 찾을 때 쓰는 소켓 태그. 사격 어빌리티가 총알을 뽑는 자리와 같다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain|Cast", meta=(Categories="CombatSocket"))
	FGameplayTag MuzzleSocketTag;

	// 하늘로 쏘는 시간(초). 이 시간이 지나면 탄막이 떨어지기 시작한다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain", meta=(ClampMin="0.01"))
	float CastDuration = 1.0f;

	// 탄막 지속 시간(초).
	UPROPERTY(EditDefaultsOnly, Category="BulletRain", meta=(ClampMin="0.1"))
	float RainDuration = 3.0f;

	// 피해 주기(초). 기본값이면 3초 동안 6번이다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain", meta=(ClampMin="0.01"))
	float DamageInterval = 0.5f;

	// 지시자가 커서를 따라가는 간격(초). 0을 넣어도 타이머가 도는 값으로 올라간다.
	UPROPERTY(EditDefaultsOnly, Category="BulletRain", meta=(ClampMin="0.001"))
	float IndicatorUpdateInterval = 0.016f;

	UPROPERTY(EditDefaultsOnly, Category="BulletRain")
	TSubclassOf<AMetropiaGroundTargetIndicator> IndicatorClass;

	UPROPERTY(EditDefaultsOnly, Category="BulletRain")
	TSubclassOf<AMetropiaBulletRainField> FieldClass;

private:
	// 매 프레임 커서 위치로 지시자를 옮긴다.
	void UpdateIndicator();

	// 좌클릭으로 확정됐을 때.
	UFUNCTION()
	void OnTargetConfirmed();

	// 우클릭이나 Esc로 취소됐을 때. 쿨다운 없이 끝낸다.
	UFUNCTION()
	void OnTargetCancelled();

	// 하늘 사격이 끝났을 때. 필드를 스폰하고 쿨다운을 걸고 어빌리티를 끝낸다.
	void OnCastFinished();

	// 하늘로 한 발 쏘는 시늉. 반동을 주고 총구 화염을 띄운다. 실제 탄은 나가지 않는다.
	void FireSkyShot();

	// 총구 자리에 화염을 띄운다. 무기 메시에 붙여서 캐릭터를 따라 움직이게 한다.
	void SpawnMuzzleFlash(class AMetropiaCharacter* Character) const;

	// 지시자를 지우고 상체 각도를 되돌린다. 종료 경로마다 빠짐없이 돈다.
	void CleanUpTargeting();

	bool GetCursorGroundLocation(FVector& OutLocation) const;

	UPROPERTY()
	TObjectPtr<AMetropiaGroundTargetIndicator> Indicator = nullptr;

	FVector ConfirmedTargetLocation = FVector::ZeroVector;

	FTimerHandle IndicatorTimerHandle;
	FTimerHandle CastTimerHandle;
	FTimerHandle SkyShotTimerHandle;

	// 남은 하늘 사격 발수.
	int32 SkyShotsRemaining = 0;
};
