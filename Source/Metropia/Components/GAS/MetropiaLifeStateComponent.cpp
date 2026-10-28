/*
* [260929] 사망 시 회피 슬로우모션과 마우스 추적 종료
* @date 2026-09-29
*/
#include "MetropiaLifeStateComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MetropiaCombatComponent.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"
#include "Metropia/Components/Character/MetropiaSlowMotionComponent.h"
#include "Net/UnrealNetwork.h"

UMetropiaLifeStateComponent::UMetropiaLifeStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

/**
 * @brief : bDead를 복제 대상으로 등록합니다
 * @details :
 *			서버에서 죽음 상태가 정해지면 모든 클라이언트가 같은 값을 받습니다
 *			bDead가 서버에서 바뀌면 클라이언트도 같은 상태를 받습니다
 */
void UMetropiaLifeStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UMetropiaLifeStateComponent, bDead);
}

/**
 * @brief : 현재 죽음 상태를 반환합니다
 * @details :
 *			CombatInterface의 IsDead 구현이 이 값을 그대로 사용합니다
 *			AttributeSet이나 Ability가 대상의 생사 상태를 확인할 때 사용합니다
 */
bool UMetropiaLifeStateComponent::IsDead() const
{
	return bDead;
}

/**
 * @brief : 캐릭터의 죽음을 서버에서 확정합니다
 * @details :
 *			서버 권한이 없거나 이미 죽은 상태면 무시합니다
 *			죽음 처리를 Multicast로 전달하고 일정 시간 뒤 Actor를 정리합니다
 *			AttributeSet이나 Ability가 대상의 생사 상태를 확인할 때 사용합니다
 */
void UMetropiaLifeStateComponent::Die()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || bDead)
	{
		return;
	}

	bDead = true;
	MulticastHandleDeath();
	
	if (bIsDestroyOnDead)
	{
		Owner->SetLifeSpan(5.f);		
	}
}

/**
 * @brief : 복제된 죽음 상태를 클라이언트 화면에 적용합니다
 * @details :
 *			늦게 접속하거나 Multicast를 놓친 클라이언트도 같은 죽음 상태가 됩니다
 *			이미 죽은 상태라면 HandleDeath로 화면 상태를 맞춥니다
 */
void UMetropiaLifeStateComponent::OnRep_Dead()
{
	if (bDead)
	{
		HandleDeath();
	}
	else
	{
		// 풀에서 되살아난 경우. 풀지 않으면 두 번째 생의 사망 연출이 HandleDeath 가드에 막힌다. ( 261022 )
		bDeathHandled = false;
	}
}

void UMetropiaLifeStateComponent::ResetForReuse()
{
	bDead = false;
	bDeathHandled = false;
}

/**
 * @brief : 모든 클라이언트에서 죽음 연출을 즉시 실행합니다
 * @details :
 *			bDead도 같이 true로 맞춰서 이후 상태 조회가 일관되게 동작합니다
 *			복제만 기다리지 않고 죽음 연출을 빠르게 보여주기 위한 Multicast입니다
 */
void UMetropiaLifeStateComponent::MulticastHandleDeath_Implementation()
{
	bDead = true;
	HandleDeath();
}

/**
 * @brief : 캐릭터를 실제 죽은 상태로 바꿉니다
 * @details :
 *			이동을 멈추고 캡슐 충돌을 끕니다
 *			무기와 Mesh에 물리를 켜서 래그돌처럼 보이게 합니다
 *			이동 정지, 캡슐 충돌 해제, 무기와 캐릭터 Mesh 래그돌을 처리합니다
 */
void UMetropiaLifeStateComponent::HandleDeath()
{
	if (bDeathHandled)
	{
		return;
	}

	bDeathHandled = true;

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	if (UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement())
	{
		MovementComponent->StopMovementImmediately();
		MovementComponent->DisableMovement();
	}

	if (UMetropiaSlowMotionComponent* SlowMotion = Character->FindComponentByClass<UMetropiaSlowMotionComponent>())
	{
		SlowMotion->CancelSlowMotion();
	}
	if (UMetropiaCombatMouseChasing* CombatChase = Character->FindComponentByClass<UMetropiaCombatMouseChasing>())
	{
		CombatChase->SetActive(false);
	}

	if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (const UMetropiaCombatComponent* CombatComponent = Character->FindComponentByClass<UMetropiaCombatComponent>())
	{
		if (USkeletalMeshComponent* Weapon = CombatComponent->GetWeaponComponent())
		{
			Weapon->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			// 플레이어 무기는 평소 틱을 끈다(애님이 없어서). 물리로 떨어지려면 다시 켜야 한다. ( 261019 )
			Weapon->SetComponentTickEnabled(true);
			Weapon->SetSimulatePhysics(true);
			Weapon->SetEnableGravity(true);
			Weapon->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
		}
	}

	// 사망 애니메이션으로 쓰러지는 플레이어는 메시를 애님에 맡긴다. ( KAN-978 )
	USkeletalMeshComponent* MeshComponent = bMeshRagdollOnDeath ? Character->GetMesh() : nullptr;
	if (MeshComponent)
	{
		MeshComponent->SetSimulatePhysics(true);
		MeshComponent->SetEnableGravity(true);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
		MeshComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	}
}
