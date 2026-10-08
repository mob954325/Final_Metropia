#pragma once

#include "CoreMinimal.h"
#include "Metropia/AbilitySystem/Ability/MetropiaDamageGameplayAbility.h"
#include "MetropiaEnemySkillAttack.generated.h"

class UAnimInstance;
class UAnimMontage;

/**
 * @brief HitCheck 말고 따로 판정을 낼 몽타주 Notify와 그 판정 구. ( KAN-729 )
 *
 * @details 한 몽타주 안에서도 타격마다 연출 위치가 다르다. AM_Byori_Common_Skill은 앞쪽 180cm에서
 *          두 번 폭발(P_Explosion_01/03)한 뒤 발밑을 내려찍는다. SkillRadius/ForwardOffset 한 쌍으로는
 *          둘 다 못 맞추므로, 폭발 타격은 Notify 이름별로 따로 적는다.
 */
USTRUCT(BlueprintType)
struct FMetropiaSkillHitCheck
{
	GENERATED_BODY()

	// 이 판정을 실행할 몽타주 Notify(PlayMontageNotify) 이름.
	UPROPERTY(EditAnywhere, Category="Skill|HitCheck")
	FName NotifyName = NAME_None;

	// 판정 구 반지름(cm). 해당 타격의 나이아가라 연출 크기에 맞춘다.
	UPROPERTY(EditAnywhere, Category="Skill|HitCheck", meta=(ClampMin="1.0"))
	float Radius = 200.f;

	// 판정 구 중심을 시전자 전방으로 미는 거리(cm).
	UPROPERTY(EditAnywhere, Category="Skill|HitCheck", meta=(ClampMin="0.0"))
	float ForwardOffset = 0.f;
};

/**
 * @brief 적(보스)이 쓰는 광역 스킬 GA. 몽타주를 재생하고 HitCheck 노티파이 시점에 큰 구 범위로 데미지를 준다. ( KAN-729 )
 * @authors : 이창진
 *
 * @details UMetropiaEnemyMeleeAttack과 골격은 같다. 다른 점은 판정 모양이다. 근접 공격은 전방
 *          캡슐이지만, 이 스킬은 시전자를 중심으로 한 구(Sphere)다. 나이아가라로 그려지는
 *          "큰 범위" 연출(예: AM_Byori_Common_Skill의 P_Hit_Dirt/P_Explosion_0)과 판정 범위를
 *          같은 수치(SkillRadius)로 맞추기 위해서다. 위치가 다른 타격(앞쪽 폭발 등)은
 *          AdditionalHitChecks에 Notify 이름별로 따로 적는다.
 *
 *          Radius를 눈으로 맞춰야 한다는 요구가 있었다. 에디터 프리뷰가 아니라 PIE 런타임에서
 *          Metropia.EnemySkill.Debug 콘솔 변수로 디버그 구를 켜는 방식을 택했다
 *          (AMetropiaBulletRainField::CVarMetropiaBulletRainDebug와 같은 패턴). 몽타주 에셋
 *          미리보기에서만 보이는 것보다, 실제 나이아가라 스케일과 카메라 비율까지 같이 보고
 *          맞출 수 있는 쪽이 더 정확하다.
 */
UCLASS()
class METROPIA_API UMetropiaEnemySkillAttack : public UMetropiaDamageGameplayAbility
{
	GENERATED_BODY()

public:
	UMetropiaEnemySkillAttack();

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

	UAnimMontage* GetMontage();
	FGameplayTag GetMontageTag();

protected:
	UFUNCTION(BlueprintCallable)
	void PerformHitCheck();

	// Origin = 시전자 위치 + 전방 * InForwardOffset, 반지름 InRadius 구로 판정한다.
	void PerformHitCheckAt(float InForwardOffset, float InRadius);

	UFUNCTION()
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UFUNCTION()
	void OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	UFUNCTION()
	void OnMontageNotifyEndReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload);

	void BindMontageDelegates(UAnimInstance* AnimInstance);
	void UnbindMontageDelegates();

	bool IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const;

	// 데미지를 넣은 뒤 추가 연출(예: 넉백, 상태이상)을 걸고 싶은 자식 클래스용 훅.
	virtual void OnSkillHitActor(AActor* TargetActor);

	// CombatInterface에서 스킬 몽타주를 검색할 태그. 비어 있으면 StartupInputTag를 쓴다.
	UPROPERTY(EditDefaultsOnly, Category="Skill")
	FGameplayTag AttackMontageTag;

	// 판정 중심이 될 구의 반지름(cm). 나이아가라 연출 범위와 맞추는 값이라 크다.
	UPROPERTY(EditDefaultsOnly, Category="Skill|HitCheck", meta=(ClampMin="1.0"))
	float SkillRadius = 500.f;

	// 판정 구 중심을 시전자 전방으로 미는 거리(cm). 0이면 자기 자신을 중심으로 하는 범위 스킬이 된다.
	UPROPERTY(EditDefaultsOnly, Category="Skill|HitCheck", meta=(ClampMin="0.0"))
	float ForwardOffset = 0.f;

	// 실제 피해 판정을 실행할 몽타주 Notify 이름. AM_Byori_Common_Skill에 이 이름으로 심어 쓴다.
	UPROPERTY(EditDefaultsOnly, Category="Skill|HitCheck")
	FName HitCheckNotifyName = TEXT("HitCheck");

	// HitCheck과 위치/크기가 다른 추가 타격. Notify 이름이 같으면 몽타주에 여러 번 심어도 된다.
	UPROPERTY(EditDefaultsOnly, Category="Skill|HitCheck")
	TArray<FMetropiaSkillHitCheck> AdditionalHitChecks;

	TWeakObjectPtr<UAnimInstance> CurrentAnimInstance;
	TWeakObjectPtr<UAnimMontage> CurrentMontage;
	int32 CurrentMontageInstanceID = INDEX_NONE;
};
