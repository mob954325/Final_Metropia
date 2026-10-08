/**
 * @class : 캐릭터의 전투용 데이터와 전투 보조 동작을 관리하는 컴포넌트입니다
 * @details :
 *			공격 몽타주, 무기 소켓 위치, 바라보기, 콤보 몽타주 멀티캐스트를 담당합니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "MetropiaCombatComponent.generated.h"

class UAnimMontage;
class USkeletalMeshComponent;

UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaCombatComponent();

	// Character가 만든 Weapon Mesh를 이 컴포넌트에 알려줍니다
	void SetWeaponComponent(USkeletalMeshComponent* InWeaponComponent);

	// 현재 전투 컴포넌트가 사용하는 무기 Mesh를 반환
	USkeletalMeshComponent* GetWeaponComponent() const;

	//캐릭터가 특정 위치를 바라보도록 회전
	void FaceTargetLocation(const FVector& TargetLocation);

	// 서버에서 콤보 공격을 시작해도 되는지 판단
	bool CanServerStartComboAttack(const FGameplayTag& MontageTag) const;

	// 서버가 확정한 콤보 몽타주를 다른 클라이언트에게 재생시킴
	void BroadcastComboAttackMontage(UAnimMontage* Montage, const FGameplayTag& MontageTag);

	// 이 캐릭터가 가진 공격 몽타주 목록을 반환
	TArray<FMontageTagContainer> GetAttackMontages() const;

	// 전달받은 MontageTag에 맞는 공격 몽타주 데이터 검색후 반환
	FMontageTagContainer GetMontageTagContainerByTag(const FGameplayTag& MontageTag) const;

	// 전투 소켓 태그에 맞는 실제 월드 위치를 반환
	FVector GetCombatSocketLocation(const FGameplayTag& SocketTag) const;

#if WITH_EDITOR
	// 공격 몽타주 목록에 한 줄 추가한다. 에디터 스크립트 전용. ( 260917 : KAN-477 )
	// FMontageTagContainer의 필드가 전부 EditDefaultsOnly라 파이썬에서 인스턴스에 못 쓴다.
	// 같은 태그가 이미 있으면 아무것도 하지 않고 false를 돌려준다. 단, 그 줄의 몽타주가 비어 있으면 채운다.
	bool AddAttackMontageEntry(const FGameplayTag& MontageTag, UAnimMontage* Montage, const FGameplayTag& SocketTag);
#endif

protected:
	// 공격 태그와 몽타주를 묶어둔 목록
	// Montage.Attack.1 같은 태그로 어떤 몽타주를 재생할지 찾습니다
	UPROPERTY(EditAnywhere, Category="Combat")
	TArray<FMontageTagContainer> AttackMontages;

	// 무기 중심 소켓 이름
	//CombatSocket.Weapon 태그가 들어오면 이 소켓 위치를 사용합니다
	UPROPERTY(EditAnywhere, Category="Combat")
	FName WeaponSocketName;

	// 왼손 기준 소켓 이름
	//CombatSocket.LeftHand 태그가 들어오면 이 소켓 위치를 사용합니다
	UPROPERTY(EditAnywhere, Category="Combat")
	FName WeaponLeftHandSocketName;

	// 오른손 기준 소켓 이름
	// CombatSocket.RightHand 태그가 들어오면 이 소켓 위치를 사용합니다
	UPROPERTY(EditAnywhere, Category="Combat")
	FName WeaponRightHandSocketName;

	// 클라이언트가 바라본 방향을 서버에도 전달
	// 공격 방향이 서버와 클라이언트에서 달라지는 것을 줄이기 위한 RPC입니다
	UFUNCTION(Server, Reliable)
	void ServerFaceTargetLocation(const FVector& TargetLocation);

	// 서버가 정한 공격 몽타주를 모든 클라이언트에 알려주기
	// 공격자 본인은 중복 재생을 피하고, 다른 플레이어 화면에서만 재생합니다
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayComboAttackMontage(UAnimMontage* Montage);

private:
	// Character가 실제로 들고 있는 무기 Mesh
	// 이 컴포넌트가 직접 생성하지 않고 Character에서 넘겨받아 사용합니다
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> WeaponComponent;
};
