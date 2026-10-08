#pragma once

#include "GameplayEffectTypes.h"
#include "MetropiaAbilityTypes.generated.h"

class UGameplayEffect;

/**
 * 맞은 적을 공중으로 띄우는 넉백 설정. RPG, 수류탄처럼 "터지는" 공격에만 켠다. ( 260929 : KAN-799 )
 * 살아남으면 발사 방향으로 포물선을 그리며 날아가고, 죽으면 래그돌이 빙글빙글 돌며 날아간다.
 */
USTRUCT(BlueprintType)
struct FMetropiaAirKnockBack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AirKnockBack")
	bool bEnabled = false;

	// 살아남은 적이 발사 방향으로 날아가는 수평 속도(cm/s). 권장 600~900.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AirKnockBack", meta=(ClampMin="0", EditCondition="bEnabled"))
	float HorizontalSpeed = 750.f;

	// 살아남은 적이 떠오르는 수직 속도(cm/s). 권장 300~500.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AirKnockBack", meta=(ClampMin="0", EditCondition="bEnabled"))
	float VerticalSpeed = 400.f;

	// 사망 래그돌 임펄스 중 위로 향하는 비율. 수평 넉백 세기에 곱한다. 0이면 기존처럼 수평으로만 민다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AirKnockBack", meta=(ClampMin="0", EditCondition="bEnabled"))
	float DeathUpRatio = 0.6f;

	// 사망 래그돌 회전 속도(도/초). 발사 방향으로 앞구르기하듯 돈다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AirKnockBack", meta=(ClampMin="0", EditCondition="bEnabled"))
	float DeathSpinSpeed = 720.f;
};


USTRUCT(BlueprintType)
struct FDamageEffectParams
{
	GENERATED_BODY()

	FDamageEffectParams(){}

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UObject> WorldContextObject = nullptr;

	UPROPERTY(BlueprintReadWrite)
	TSubclassOf<UGameplayEffect> DamageGameplayEffectClass = nullptr;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UAbilitySystemComponent> SourceAbilitySystemComponent;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UAbilitySystemComponent> TargetAbilitySystemComponent;

	UPROPERTY(BlueprintReadWrite)
	float BaseDamage = 0.f;

	UPROPERTY(BlueprintReadWrite)
	float AbilityLevel = 1.f;

	UPROPERTY(BlueprintReadWrite)
	FGameplayTag DamageType = FGameplayTag();

	// 이 공격으로 적이 죽었을 때 사망 래그돌에 줄 넉백 세기. 0이면 몬스터 기본값을 쓴다. ( 260929 : KAN-799 )
	UPROPERTY(BlueprintReadWrite)
	float KnockBackPower = 0.f;

};
