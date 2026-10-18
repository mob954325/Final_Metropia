/**
 * @class : 공격 관련 로직을 인터페이스로 분리해둡니다
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "MetropiaCombatInterface.generated.h"

class UAnimMontage;
class USoundBase;

/**
 * @struct : 애님 몽타주 실행을 위한 구조체
 * @brief
 *			더 많은 정보를 담아도 되지만 일단은 필요한 것만 추가
 */
USTRUCT(BlueprintType)
struct FMontageTagContainer
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	UAnimMontage* Montage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag MontageTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag SocketTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	USoundBase* HitSound = nullptr;

};

UINTERFACE(MinimalAPI)
class UMetropiaCombatInterface : public UInterface
{
	GENERATED_BODY()
};

class METROPIA_API IMetropiaCombatInterface
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	TArray<FMontageTagContainer> GetAttackMontages();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	FMontageTagContainer GetMontageTagContainersByTag(const FGameplayTag& MontageTag);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	FVector GetCombatSocketLocation(const FGameplayTag& MontageTag);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool IsDead() const;

	//캐릭터가 죽었을 때 실행할 공통 진입점입니다
	// AttributeSet은 대상 클래스가 무엇인지 몰라도 이 인터페이스만 보고 죽음 처리를 호출할 수 있습니다
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void Die(AActor* SourceActor);
	
	// 피격 시 호출되는 함수 ( 이성호 260616 추가 )
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void OnHit(AActor* SourceActor, AActor* TargetActor);

	// 무적 상태인지 여부. true면 PostGameplayEffectExecute에서 모든 속성 변경(데미지 포함)을 무시합니다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool IsInvulnerable() const;

	// 원거리 명중 시 혈흔(피 튀김/바닥 데칼)을 남길지 여부. 기본값은 false — 플레이어 캐릭터는 오버라이드하지 않아 자동으로 제외된다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool CanBleed() const;
};
