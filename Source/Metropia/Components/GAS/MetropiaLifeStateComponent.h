/**
 * @class : 캐릭터의 생사 상태를 관리하는 컴포넌트입니다
 * @details :
 *			죽음 상태 복제, Die 처리, 이동 정지, 충돌 해제, 래그돌 전환을 담당합니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaLifeStateComponent.generated.h"

UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaLifeStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaLifeStateComponent();

	// 죽음 상태를 네트워크로 복제하기 위해 등록합니다
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 현재 캐릭터가 죽었는지 반환합니다
	UFUNCTION(BlueprintPure, Category="Combat")
	bool IsDead() const;

	// 캐릭터를 죽음 상태로 전환합니다
	UFUNCTION(BlueprintCallable, Category="Combat")
	void Die();

	// false면 죽을 때 캐릭터 메시를 래그돌로 만들지 않는다(이동 정지·캡슐·무기 낙하는 그대로). ( KAN-978 )
	// 플레이어가 사망 연출 시퀀스의 사망 애니메이션으로 쓰러질 때 Die() 전에 끈다. 적은 그대로 래그돌이다.
	void SetMeshRagdollOnDeath(bool bInRagdoll) { bMeshRagdollOnDeath = bInRagdoll; }

	// 죽을 때 SetLifeSpan으로 액터를 제거하는지. 적이 디졸브 길이에 맞춰 제거 시점을 다시 잡을 때 확인한다.
	bool IsDestroyOnDead() const { return bIsDestroyOnDead; }

	// 풀에서 다시 꺼낸 적을 살아있는 상태로 되돌린다. 사망 처리 플래그만 푼다. 물리/충돌 복원은 적 쪽이 한다. ( 261022 )
	void ResetForReuse();

protected:
	// 서버에서 확정된 죽음 상태
	// OnRep_Dead를 통해 늦게 들어온 클라이언트도 죽음 처리를 적용합니다
	UPROPERTY(ReplicatedUsing=OnRep_Dead, BlueprintReadOnly, Category="Combat")
	bool bDead = false;

	// bDead가 클라이언트에 복제되었을 때 호출
	UFUNCTION()
	void OnRep_Dead();

	// 서버의 죽음 확정을 모든 클라이언트에게 즉시 알려줍니다
	UFUNCTION(NetMulticast, Reliable)
	void MulticastHandleDeath();

private:
	// 실제 죽음 처리를 월드에 반영합니다
	void HandleDeath();

	// 죽음 처리가 여러 번 실행되는 것을 막는 플래그입니다
	// OnRep와 Multicast가 비슷한 시점에 들어와도 한 번만 처리합니다
	bool bDeathHandled = false;

	bool bMeshRagdollOnDeath = true;

	// 임시 추가 변수, 사망 시 SetLifeSpan 호출 여부 변수 ( 260614 : 이성호 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat", meta = (AllowPrivateAccess = true))	
	bool bIsDestroyOnDead = true;
};
