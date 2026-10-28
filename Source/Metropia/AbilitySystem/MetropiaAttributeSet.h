/*
* [260929] 사용하지 않는 플레이어 최소 체력 설정 제거
* @date 2026-09-29
*/
/**
 * @class : GAS에서 숫자관련 속성들을 관리하는 UMetropiaAttributeSet 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "GameplayEffectTypes.h"
#include "Metropia/MetropiaAbilityTypes.h"
#include "MetropiaAttributeSet.generated.h"

class ACharacter;

/**
 * @brief : GAS에서 지원하는 define 문입니다. 이걸 해주면 Get, Set 함수를 자동생성해줍니다.
 * @details :
 * 		C#에서 레플리케이션 되는 변수를 그대로 쓰는 그 방법처럼 쓸 수 있습니다.
 * 		GetOwningAbilitySystemComponent등의 함수를 사용해서 가져옵니다. 코딩이 쉬워지니까 씀
 */
#define METROPIA_PROPERTY(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

USTRUCT()
struct FEffectProperties
{
	GENERATED_BODY()

	FEffectProperties(){}

	FGameplayEffectContextHandle EffectContextHandle;

	/**
	 *		TODO 필요한 것만 정의해서 옮겨두자.
	 *		이후에 필요하면 다른 클래스나 컴포넌트를 추가할 것
	 */

	// 여기는 Effect를 발생시킨 Source 쪽 정보들
	UPROPERTY()
	UAbilitySystemComponent* SourceAbilitySystemComponent = nullptr;

	UPROPERTY()
	AActor* SourceAvatarActor = nullptr;

	UPROPERTY()
	AController* SourceController = nullptr;

	UPROPERTY()
	ACharacter* SourceCharacter = nullptr;

	// 여기는 Effect를 적용받는 Target 쪽 정보들
	UPROPERTY()
	UAbilitySystemComponent* TargetAbilitySystemComponent = nullptr;

	UPROPERTY()
	AActor* TargetAvatarActor = nullptr;

	UPROPERTY()
	AController* TargetController = nullptr;

	UPROPERTY()
	ACharacter* TargetCharacter = nullptr;
};

UCLASS()
class METROPIA_API UMetropiaAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UMetropiaAttributeSet();
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * @brief : 값이 변경되기 전에 실행되는 훅 함수들
	 * @details :
	 * 		0 <= NewValue <= MaxHealth 이런 느낌
	 * 		만약 현재 체력이 50이고 최대체력이 100인데 갑자기 200만큼 회복하면 250이 되어야 하는데, 되어야하기 이전에 여기서
	 * 		최대치를 검사하고 100으로 바꿔줌. Clamp 써서 함
	 */
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;
	// Spec은 데미지 숫자 연출(헤드샷 여부)에만 쓴다. ( 261021 : KAN-1025 )
	void HandleIncomingDamage(const FEffectProperties& Props, const FGameplayEffectSpec& Spec);
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

	void SetEffectProperties(const FGameplayEffectModCallbackData& OutData, FEffectProperties& OutEffectProperties) const;

	// 태그에 해당하는 Attribute를 매핑
	TMap<FGameplayTag, TBaseStaticDelegateInstance<FGameplayAttribute(), FDefaultDelegateUserPolicy>::FFuncPtr> TagToAttributes;

	// 체력, 마나 등 바이탈 수치
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Vital Attributes")
	FGameplayAttributeData MaxHealth;
	METROPIA_PROPERTY(UMetropiaAttributeSet, MaxHealth);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "Vital Attributes")
	FGameplayAttributeData MaxMana;
	METROPIA_PROPERTY(UMetropiaAttributeSet, MaxMana);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Vital Attributes" )
	FGameplayAttributeData Health;
	METROPIA_PROPERTY(UMetropiaAttributeSet, Health);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "Vital Attributes" )
	FGameplayAttributeData Mana;
	METROPIA_PROPERTY(UMetropiaAttributeSet, Mana);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxStamina, Category = "Vital Attributes")
	FGameplayAttributeData MaxStamina;
	METROPIA_PROPERTY(UMetropiaAttributeSet, MaxStamina);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Stamina, Category = "Vital Attributes")
	FGameplayAttributeData Stamina;
	METROPIA_PROPERTY(UMetropiaAttributeSet, Stamina);

	UPROPERTY(BlueprintReadOnly, Category = "Meta Attributes")
	FGameplayAttributeData IncomingDamage;
	
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MoveSpeedMultiplier, Category = "Movement")
	FGameplayAttributeData MoveSpeedMultiplier = 1.0f; // 이동속도 조절용 어트리뷰트 데이터 추가 (260922 : 이성호) (ex> 이동속도 디버프)
	METROPIA_PROPERTY(UMetropiaAttributeSet, MoveSpeedMultiplier);

	// 데미지
	METROPIA_PROPERTY(UMetropiaAttributeSet, IncomingDamage);

	// 플레이어 캐릭터는 데미지를 받아도 이 값 밑으로 체력이 내려가지 않습니다. 적/AI에는 적용되지 않습니다.
	// [260929] 위 제한과 PlayerMinHealth 설정을 제거했다. 플레이어도 체력 0에서 사망한다.

	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldHealth) const;

	UFUNCTION()
	void OnRep_Mana(const FGameplayAttributeData& OldMana) const;

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth) const;

	UFUNCTION()
	void OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana) const;

	UFUNCTION()
	void OnRep_Stamina(const FGameplayAttributeData& OldStamina) const;

	UFUNCTION()
	void OnRep_MaxStamina(const FGameplayAttributeData& OldMaxStamina) const;
	
	UFUNCTION()
	void OnRep_MoveSpeedMultiplier(const FGameplayAttributeData& OldValue);

protected:
	static FName GetEnemyAttackedSoundIdForSourceObject(const UObject* SourceObject);
	static void ResolveKnockBackForEffect(
		const FGameplayEffectContextHandle& EffectContextHandle,
		float& OutKnockBackPower,
		FMetropiaAirKnockBack& OutAirKnockBack);
	static FName GetPlayerHitSoundId();
};
