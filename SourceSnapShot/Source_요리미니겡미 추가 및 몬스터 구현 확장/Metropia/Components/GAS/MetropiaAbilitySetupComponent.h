/**
 * @class : 캐릭터의 최초 GAS Ability를 부여하는 컴포넌트 클래스
 * @details :
 *		ASC ActorInfo 초기화, 시작 Ability 부여, 기본 Attribute Effect 적용을 담당합니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaAbilitySetupComponent.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;
class UGameplayEffect;
class UMetropiaAbilitySystemComponent;

UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaAbilitySetupComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaAbilitySetupComponent();

	// ASC가 OwnerActor와 AvatarActor를 알 수 있게 연결합니다
	void InitializeAbilityActorInfo(UAbilitySystemComponent* AbilitySystemComponent, AActor* OwnerActor, AActor* AvatarActor) const;

	//캐릭터가 시작할 때 가지고 있을 Ability들을 ASC에 부여합니다
	void GrantStartupAbilities(UMetropiaAbilitySystemComponent* AbilitySystemComponent) const;

	// 캐릭터의 기본 체력 / 마나 같은 Attribute 값을 세팅합니다
	void InitializeDefaultAttributes(UAbilitySystemComponent* AbilitySystemComponent, UObject* SourceObject) const;


	// 캐릭터 BeginPlay에서 부르는 GAS 전체 초기화 함수입니다
	void InitializeCharacterAbilities(UMetropiaAbilitySystemComponent* AbilitySystemComponent, AActor* OwnerActor, AActor* AvatarActor) const;

protected:
	// 최초 실행 시 캐릭터에게 줄 Ability 목록. 블루프린트에서 GA_MeleeAttack, GA_Roll 같은 Ability Blueprint들을 넣습니다.
	UPROPERTY(EditAnywhere, Category="Abilities")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	// 시작 체력 / 마나를 부여할 GameplayEffect입니다. 보통 GE_InitVitals 같은 초기화 전용 GE를 넣습니다
	UPROPERTY(EditDefaultsOnly, Category="Abilities")
	TSubclassOf<UGameplayEffect> InitVitalsEffectClass;

private:
	// 실제로 부여할 시작 Ability 목록을 정리해서 반환합니다
	TArray<TSubclassOf<UGameplayAbility>> ResolveStartupAbilities() const;

	// 이 컴포넌트의 Owner가 서버 권한을 가진 상태인지 확인합니다
	bool HasAuthority() const;
};
