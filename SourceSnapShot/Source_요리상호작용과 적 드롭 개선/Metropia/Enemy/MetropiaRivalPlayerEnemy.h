#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaNoiseReceiverInterface.h"
#include "MetropiaRivalPlayerEnemy.generated.h"

class AMetropiaBattleBoardMapManagerActor;
class UInv_InventoryItem;
class UMetropiaEnemyMapMoverComponent;
class USkeletalMesh;
class USkeletalMeshComponent;

// note 이거 AMetropiaCharacter의 state 구조체랑 동일함. ( 데이터 구조체 따로 불리되었으면 그거 사용하고 해당 주석 제거 )
USTRUCT(BlueprintType)  
struct FMetropiaRivalEquippedWeaponVisualState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMesh> WeaponMesh = nullptr;

	UPROPERTY()
	FName AttachSocketName{TEXT("WeaponHandSocket")};

	UPROPERTY()
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY()
	bool bHasWeaponMesh = false;
};

/**
 * @brief pvp플레이어를 대신하는 적 캐릭터 컴포넌트
 * @authors 이성호
 * @details 기본 몬스터가 아닌 맵을 직접 이동하고, 플레이어와 유사한 행동을하는 캐릭터 클래스
 *			AMetropiaBattleBoardMapManagerActor의 beginPlay에서 스폰된다.
 */
UCLASS()
class METROPIA_API AMetropiaRivalPlayerEnemy : public AMetropiaEnemyCharacterBase, public IMetropiaNoiseReceiverInterface
{
	GENERATED_BODY()
	
public:
	AMetropiaRivalPlayerEnemy();
	
	virtual void BeginPlay() override;
	virtual void OnNoiseDetected_Implementation(ENoiseType noiseType, const FSubwayLocationData& emitLocation) override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaEnemyMapMoverComponent> mapMoverComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USkeletalMeshComponent> weaponMesh;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Die_Implementation(AActor* SourceActor) override;	
private:
	UFUNCTION()
	void HandleInventoryEquipmentChanged(UInv_InventoryItem* Item);
	
	void RefreshEquippedWeaponVisual();
	
	void SetEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName, FTransform RelativeTransform);
	void ClearEquippedWeaponMesh();
	void ApplyEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName, const FTransform& RelativeTransform);
	
	void FindWeaponAndEquip();

	UPROPERTY(ReplicatedUsing=OnRep_EquippedWeaponVisualState)
	FMetropiaRivalEquippedWeaponVisualState EquippedWeaponVisualState;

	UFUNCTION()
	void OnRep_EquippedWeaponVisualState();
};
