/**
 * @class : 캐릭터 시스템을 구현하기 위한 클래스
 * @authors : 이창진
*/

#include "MetropiaCharacter.h"

#include "Components/SkeletalMeshComponent.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Components/GAS/MetropiaAbilitySetupComponent.h"
#include "Metropia/Components/GAS/MetropiaCharacterPresentationComponent.h"
#include "Metropia/Components/GAS/MetropiaCombatComponent.h"
#include "Metropia/Components/GAS/MetropiaInteractionComponent.h"
#include "Metropia/Components/GAS/MetropiaLifeStateComponent.h"
#include "Metropia/Components/Player/MetropiaWorldMinimapComponent.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardMapComponent.h"

AMetropiaCharacter::AMetropiaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	Weapon = CreateDefaultSubobject<USkeletalMeshComponent>("Weapon");
	Weapon->SetupAttachment(GetMesh(), FName("WeaponHandSocket"));
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	AbilitySystemComponent = CreateDefaultSubobject<UMetropiaAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UMetropiaAttributeSet>("AttributeSet");

	AbilitySetupComponent = CreateDefaultSubobject<UMetropiaAbilitySetupComponent>("AbilitySetupComponent");
	CombatComponent = CreateDefaultSubobject<UMetropiaCombatComponent>("CombatComponent");
	InteractionComponent = CreateDefaultSubobject<UMetropiaInteractionComponent>("InteractionComponent");
	LifeStateComponent = CreateDefaultSubobject<UMetropiaLifeStateComponent>("LifeStateComponent");
	PresentationComponent = CreateDefaultSubobject<UMetropiaCharacterPresentationComponent>("PresentationComponent");
	WorldMinimapComponent = CreateDefaultSubobject<UMetropiaWorldMinimapComponent>("WorldMinimapComponent");
	BattleBoardMap = CreateDefaultSubobject<UMetropiaBattleBoardMapComponent>("BattleBoardMapComponent"); // 배틀 맵 추가 ( 260513 : 이성호 )

	if (CombatComponent)
	{
		CombatComponent->SetWeaponComponent(Weapon);
	}
}

void AMetropiaCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (CombatComponent)
	{
		CombatComponent->SetWeaponComponent(Weapon);
	}

	check(AbilitySystemComponent);
	if (AbilitySetupComponent)
	{
		AbilitySetupComponent->InitializeCharacterAbilities(AbilitySystemComponent, this, this);
	}
	else
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}

	if (PresentationComponent)
	{
		PresentationComponent->InitializePresentation();
	}
	
	if (BattleBoardMap)
	{
		BattleBoardMap->EnsureLocalMiniMapReady(this);
	}
}

void AMetropiaCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	RefreshPresentation();
	TryCreateBattleBoardMap();
}

void AMetropiaCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	RefreshPresentation();
	TryCreateBattleBoardMap();
}

void AMetropiaCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();

	RefreshPresentation();
}

void AMetropiaCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	RefreshPresentation();
}

void AMetropiaCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AMetropiaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

UAbilitySystemComponent* AMetropiaCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMetropiaCharacter::RequestNameTagRefresh()
{
	if (PresentationComponent)
	{
		PresentationComponent->RequestNameTagRefresh();
	}
}

void AMetropiaCharacter::FaceTargetLocation(const FVector& TargetLocation)
{
	if (CombatComponent)
	{
		CombatComponent->FaceTargetLocation(TargetLocation);
	}
}

bool AMetropiaCharacter::CanServerStartComboAttack(const FGameplayTag& MontageTag) const
{
	return CombatComponent ? CombatComponent->CanServerStartComboAttack(MontageTag) : true;
}

void AMetropiaCharacter::BroadcastComboAttackMontage(UAnimMontage* Montage, const FGameplayTag& MontageTag)
{
	if (CombatComponent)
	{
		CombatComponent->BroadcastComboAttackMontage(Montage, MontageTag);
	}
}

TArray<FMontageTagContainer> AMetropiaCharacter::GetAttackMontages_Implementation()
{
	return CombatComponent ? CombatComponent->GetAttackMontages() : TArray<FMontageTagContainer>();
}

FMontageTagContainer AMetropiaCharacter::GetMontageTagContainersByTag_Implementation(const FGameplayTag& MontageTag)
{
	return CombatComponent ? CombatComponent->GetMontageTagContainerByTag(MontageTag) : FMontageTagContainer();
}

FVector AMetropiaCharacter::GetCombatSocketLocation_Implementation(const FGameplayTag& MontageTag)
{
	return CombatComponent ? CombatComponent->GetCombatSocketLocation(MontageTag) : FVector();
}

bool AMetropiaCharacter::IsDead_Implementation() const
{
	return LifeStateComponent && LifeStateComponent->IsDead();
}

void AMetropiaCharacter::Die_Implementation()
{
	if (LifeStateComponent)
	{
		LifeStateComponent->Die();
	}
}

TArray<FInteractionMontageContainer> AMetropiaCharacter::GetInteractionMontages_Implementation()
{
	return InteractionComponent ? InteractionComponent->GetInteractionMontages() : TArray<FInteractionMontageContainer>();
}

FInteractionMontageContainer AMetropiaCharacter::GetInteractionMontageByTag_Implementation(const FGameplayTag& InteractionTag)
{
	return InteractionComponent ? InteractionComponent->GetInteractionMontageByTag(InteractionTag) : FInteractionMontageContainer();
}

FVector AMetropiaCharacter::GetInteractionSocketLocation_Implementation(const FGameplayTag& InteractionTag)
{
	return InteractionComponent ? InteractionComponent->GetInteractionSocketLocation(InteractionTag) : FVector();
}

void AMetropiaCharacter::RefreshPresentation()
{
	if (!PresentationComponent)
	{
		return;
	}

	PresentationComponent->RequestAppearanceRefresh();
	PresentationComponent->RequestNameTagRefresh();
}

/**
 * @brief EnsureLocalMiniMapReady 호출 함수
 */
void AMetropiaCharacter::TryCreateBattleBoardMap()
{
	if (BattleBoardMap)
	{
		BattleBoardMap->EnsureLocalMiniMapReady(this);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaCharacter::TryCreateBattleBoardMap() : BattleBoardMapComponent is nullptr"));
	}
}