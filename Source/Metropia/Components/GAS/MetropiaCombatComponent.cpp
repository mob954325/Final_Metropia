#include "MetropiaCombatComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaCombatComponent::UMetropiaCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

/**
 * @brief : 전투 컴포넌트가 사용할 무기 Mesh를 저장합니다
 * @details :
 *		Character 생성자와 BeginPlay에서 Weapon 포인터를 넘겨 연결합니다
 *		소켓 위치 계산과 죽음 처리에서 같은 무기 컴포넌트를 사용하기 위한 연결입니다
 */
void UMetropiaCombatComponent::SetWeaponComponent(USkeletalMeshComponent* InWeaponComponent)
{
	WeaponComponent = InWeaponComponent;
}

/**
 * @brief : 연결된 무기 Mesh를 반환합니다
 * @details :
 *			LifeStateComponent가 죽음 처리 때 무기를 떨어뜨릴 때 사용합니다
 *			다른 컴포넌트가 무기 물리나 위치가 필요할 때 사용합니다
 */
USkeletalMeshComponent* UMetropiaCombatComponent::GetWeaponComponent() const
{
	return WeaponComponent;
}

/**
 * @brief : Owner 캐릭터를 목표 위치 방향으로 돌립니다
 * @details :
 *			- 로컬에서는 즉시 회전해서 조작감을 살립니다
 *			- 서버가 아닌 경우 서버 RPC로 같은 회전을 요청합니다
 *			- 로컬에서 먼저 돌리고, 서버에도 같은 목표 위치를 보내 동기화합니다
 *			
*	@note	: TAG : 캐릭터 방향
 */
void UMetropiaCombatComponent::FaceTargetLocation(const FVector& TargetLocation)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	FRotator FacingRotation;
	if (!UMetropiaMathLibrary::TryMakeFacingRotation(Owner->GetActorLocation(), TargetLocation, FacingRotation))
	{
		return;
	}

	Owner->SetActorRotation(FacingRotation);

	if (!Owner->HasAuthority())
	{
		ServerFaceTargetLocation(TargetLocation);
	}
}

/**
 * @brief : 콤보 공격 시작 가능 여부를 검사합니다
 * @details :
 *		지금은 조건이 없지만, 이후 공격 불가 상태를 한 곳에서 막을 수 있게 둔 함수입니다
 *		TODO 현재는 항상 true지만, 이후 스태미나 / 상태이상 / 무기 조건을 추가하면 됩니다
 */
bool UMetropiaCombatComponent::CanServerStartComboAttack(const FGameplayTag& MontageTag) const
{
	return true;
}

/**
 * @brief : 서버에서 확정된 콤보 몽타주를 다른 클라이언트에게 전파합니다
 * @details :
 *		서버 권한이 없거나 몽타주가 없으면 아무것도 하지 않습니다
 *		공격자 본인 화면은 로컬 예측으로 재생하고, 다른 화면은 Multicast로 맞춥니다
 */
void UMetropiaCombatComponent::BroadcastComboAttackMontage(UAnimMontage* Montage, const FGameplayTag& MontageTag)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || !Montage)
	{
		return;
	}

	if (!CanServerStartComboAttack(MontageTag))
	{
		return;
	}

	MulticastPlayComboAttackMontage(Montage);
}

/**
 * @brief : 전체 공격 몽타주 목록을 반환합니다
 * @details :
 *			Character의 CombatInterface 구현에서 그대로 Ability 쪽에 전달됩니다
 *			Ability가 태그 기반으로 몽타주를 찾을 때 사용합니다
 */
TArray<FMontageTagContainer> UMetropiaCombatComponent::GetAttackMontages() const
{
	return AttackMontages;
}

/**
 * @brief : 태그와 일치하는 공격 몽타주 데이터를 찾습니다
 * @details :
 *		Ability는 Montage.Attack.1 같은 태그만 알고 이 함수로 실제 몽타주를 가져갑니다
 *		못 찾으면 빈 FMontageTagContainer를 반환합니다
 */
FMontageTagContainer UMetropiaCombatComponent::GetMontageTagContainerByTag(const FGameplayTag& MontageTag) const
{
	for (const FMontageTagContainer& MontageContainer : AttackMontages)
	{
		if (MontageContainer.MontageTag == MontageTag)
		{
			return MontageContainer;
		}
	}

	return FMontageTagContainer();
}

/**
 * @brief : 전투 소켓 태그를 실제 소켓 위치로 바꿉니다
 * @details :
 *		태그는 게임 로직에서 쓰고, FName 소켓은 애셋 / Mesh 쪽 이름과 연결됩니다
 *		근접 판정, 투사체 발사 위치, 상호작용 위치 계산에 사용합니다
 */
FVector UMetropiaCombatComponent::GetCombatSocketLocation(const FGameplayTag& SocketTag) const
{
	if (!IsValid(WeaponComponent))
	{
		UE_LOG(LogGameplayTags, Error, TEXT("UMetropiaCombatComponent: WeaponComponent is not assigned to owner [%s]"), *GetNameSafe(GetOwner()));
		return FVector();
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	if (SocketTag.MatchesTagExact(GameplayTags.CombatSocket_Weapon))
	{
		return WeaponComponent->GetSocketLocation(WeaponSocketName);
	}
	if (SocketTag.MatchesTagExact(GameplayTags.CombatSocket_LeftHand))
	{
		return WeaponComponent->GetSocketLocation(WeaponLeftHandSocketName);
	}
	if (SocketTag.MatchesTagExact(GameplayTags.CombatSocket_RightHand))
	{
		return WeaponComponent->GetSocketLocation(WeaponRightHandSocketName);
	}

	return FVector();
}

/**
 * @brief : 클라이언트가 요청한 바라보기 회전을 서버에서 적용합니다
 * @details : 서버도 같은 목표 위치 기준으로 다시 계산해서 회전값을 확정합니다
 */
void UMetropiaCombatComponent::ServerFaceTargetLocation_Implementation(const FVector& TargetLocation)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	FRotator FacingRotation;
	if (UMetropiaMathLibrary::TryMakeFacingRotation(Owner->GetActorLocation(), TargetLocation, FacingRotation))
	{
		Owner->SetActorRotation(FacingRotation);
	}
}

/**
 * @brief : 다른 클라이언트 화면에서 콤보 몽타주를 재생합니다
 * @details : 서버와 로컬 플레이어는 이미 처리했으므로 중복 재생을 피합니다
 */
void UMetropiaCombatComponent::MulticastPlayComboAttackMontage_Implementation(UAnimMontage* Montage)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !Montage || Character->HasAuthority() || Character->IsLocallyControlled())
	{
		return;
	}

	UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}

	if (!AnimInstance->Montage_IsPlaying(Montage))
	{
		AnimInstance->Montage_Play(Montage);
	}
}

#if WITH_EDITOR
bool UMetropiaCombatComponent::AddAttackMontageEntry(const FGameplayTag& MontageTag, UAnimMontage* Montage, const FGameplayTag& SocketTag)
{
	if (!MontageTag.IsValid() || !IsValid(Montage))
	{
		return false;
	}

	for (FMontageTagContainer& Entry : AttackMontages)
	{
		if (Entry.MontageTag == MontageTag)
		{
			// 태그만 있고 몽타주가 빠진 줄은 채운다. 손으로 넣은 몽타주는 덮어쓰지 않는다. ( 261002 : KAN-865 )
			if (IsValid(Entry.Montage))
			{
				return false;
			}

			Entry.Montage = Montage;
			if (!Entry.SocketTag.IsValid())
			{
				Entry.SocketTag = SocketTag;
			}
			return true;
		}
	}

	FMontageTagContainer& NewEntry = AttackMontages.AddDefaulted_GetRef();
	NewEntry.MontageTag = MontageTag;
	NewEntry.Montage = Montage;
	NewEntry.SocketTag = SocketTag;
	return true;
}
#endif
