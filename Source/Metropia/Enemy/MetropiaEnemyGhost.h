#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "MetropiaEnemyGhost.generated.h"

class UMetropiaInvisibleAbility;
/**
 * @brief 유령이 사용할 캐릭터 클래스
 * @author 이성호
 * @details 투명 어빌리티를 켰다 껐다를 반복해서 투명효과를 준다.
 *			1. 투명 <-> 불투명 번갈아가면서 깜빡임
 *			2. 피격되면 투명 비활성화
 *			3. 공격 시 투명 비활성화 
 */
UCLASS()
class METROPIA_API AMetropiaEnemyGhost : public AMetropiaEnemyCharacterBase
{
	GENERATED_BODY()
	
public:	
	AMetropiaEnemyGhost();
	virtual void BeginPlay() override;	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	virtual void OnHit_Implementation(AActor* SourceActor, AActor* TargetActor) override;	
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Data|Ghost")
	FGameplayTag InvisibleTag; // 투명 어빌리티 태그
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Data|Ghost")
	FGameplayTag InvisibleStateTag; // 비교할 투명 어빌리티 상태 태그 

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Data|Ghost")	
	float HitDelay = 2.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Data|Ghost")	
	float InvisibleTime = 2.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Data|Ghost")	
	float UnInvisibleTime = 5.f;
	
protected:
	virtual void Die_Implementation(AActor* SourceActor) override;
	virtual void OnTryAttack() override;

	// 풀로 돌아갈 때 투명 타이머와 투명 상태를 끄고, 다시 나올 때 BeginPlay처럼 투명 주기를 시작한다. ( 261022 )
	virtual void OnEnterPool() override;
	virtual void OnResetForReuse() override;

	void ClearTimers();
	void CachingInvisibleAbility();
	
	void OnHitTimer();
	void TryCreateInvisibleTimer();	
	
	bool IsActiveInvisible() const;
	void DeActiveInvisible() const;	
	
	
	FGameplayAbilitySpecHandle CachedInvisibleAbilityHandle;
	
	// 피격 시 실행될 타이머 
	FTimerHandle HitDelayTimerHandle;
	
	// 투명 어빌리티를 실행하는 타이머 
	FTimerHandle InvisibleTimerHandle;
	
	// 투명 어빌리티 실행 가능 여부 
	bool bCanInvisible = true;
};
