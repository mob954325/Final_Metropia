/**
 * @class : 캐릭터 시스템을 구현하기 위한 클래스
 * @authors : 이창진
*/

#include "MetropiaCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/MetropiaAttributeSet.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaCorridorBase.h"
#include "Metropia/Components/GAS/MetropiaAbilitySetupComponent.h"
#include "Metropia/Components/GAS/MetropiaCharacterPresentationComponent.h"
#include "Metropia/Components/GAS/MetropiaCombatComponent.h"
#include "Metropia/Components/GAS/MetropiaInteractionComponent.h"
#include "Metropia/Components/GAS/MetropiaLifeStateComponent.h"
#include "Metropia/Components/Character/MetropiaWorldMinimapComponent.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardMapComponent.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"
#include "Metropia/Components/Character/MetropiaNoiseComponent.h"
#include "Metropia/Components/Character/MetropiaMouseBeam.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
#include "Metropia/Vision/MetropiaVisionVignetteComponent.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "Net/UnrealNetwork.h"

namespace MetropiaCharacterWeapon
{
	const FName DefaultWeaponSocketName(TEXT("WeaponHandSocket"));
}

AMetropiaCharacter::AMetropiaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	Weapon = CreateDefaultSubobject<USkeletalMeshComponent>("Weapon");
	Weapon->SetupAttachment(GetMesh(), MetropiaCharacterWeapon::DefaultWeaponSocketName);
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Weapon->SetIsReplicated(true);
	Weapon->SetHiddenInGame(true);

	CharacterOutline = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Character_Outline"));
	CharacterOutline->SetupAttachment(GetMesh());
	CharacterOutline->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CharacterOutline->SetGenerateOverlapEvents(false);
	CharacterOutline->SetLeaderPoseComponent(GetMesh());
	CharacterOutline->bUseBoundsFromLeaderPoseComponent = true;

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
	NoiseComponent = CreateDefaultSubobject<UMetropiaNoiseComponent>("MetropiaNoiseComponent");		  // 노이즈 컴포넌트 추가 ( 260609 : 이성호 )
	MouseBeamComponent = CreateDefaultSubobject<UMetropiaMouseBeam>("MouseBeamComponent");
	MouseBeamComponent->SetWeaponComponent(Weapon);
	CombatMouseChasingComponent = CreateDefaultSubobject<UMetropiaCombatMouseChasing>("CombatMouseChasingComponent");
	RoutingRangeComponent = CreateDefaultSubobject<UMetropiaRoutingRangeComponent>("RoutingRangeComponent");
	VisionVignetteComponent = CreateDefaultSubobject<UMetropiaVisionVignetteComponent>("VisionVignetteComponent");

	if (CombatComponent)
	{
		CombatComponent->SetWeaponComponent(Weapon);
	}
}

void AMetropiaCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, EquippedWeaponVisualState);
	DOREPLIFETIME(ThisClass, bIsRangedAiming);
	DOREPLIFETIME(ThisClass, bIsCombatReloading);
}

/**
 * @note TAG : 보드 미니맵 생성 시도 지점 ( BeginPlay, PossessedBy, OnRep_PlayerState 총 3곳에서 시도함 )
 */
void AMetropiaCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (CombatComponent)
	{
		CombatComponent->SetWeaponComponent(Weapon);
	}

	if (MouseBeamComponent)
	{
		MouseBeamComponent->SetWeaponComponent(Weapon);
	}

	if (CharacterOutline)
	{
		CharacterOutline->SetLeaderPoseComponent(GetMesh(), true);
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
		TryCreateBattleBoardMap();
	}
	
	RefreshMapText();
	RefreshCombatMoveSpeed();
	CaptureCameraDefaults(); // 기본 카메라 값 캐싱 ( 컴포넌트 미준비 시 UpdateCameraProfile/Apply 에서 지연 캐싱 )
}

void AMetropiaCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	RefreshPresentation();
	// TryCreateBattleBoardMap();
	
	SetGenericTeamId(7);
}

void AMetropiaCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	RefreshPresentation();
	// TryCreateBattleBoardMap();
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

	UpdateRangedAimCameraOffset(DeltaTime);
	UpdateCameraProfile(DeltaTime);
	if (CombatMouseChasingComponent)
	{
		CombatMouseChasingComponent->FaceMouseTarget(DeltaTime);
	}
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

void AMetropiaCharacter::SetEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName, FTransform RelativeTransform)
{
	if (!HasAuthority())
	{
		return;
	}

	EquippedWeaponVisualState.WeaponMesh = InWeaponMesh;
	EquippedWeaponVisualState.AttachSocketName = AttachSocketName.IsNone() ? MetropiaCharacterWeapon::DefaultWeaponSocketName : AttachSocketName;
	EquippedWeaponVisualState.RelativeTransform = RelativeTransform;
	EquippedWeaponVisualState.bHasWeaponMesh = IsValid(InWeaponMesh);

	ApplyEquippedWeaponMesh(
		EquippedWeaponVisualState.WeaponMesh,
		EquippedWeaponVisualState.AttachSocketName,
		EquippedWeaponVisualState.RelativeTransform);
	ForceNetUpdate();
}

USkeletalMeshComponent* AMetropiaCharacter::GetWeaponMeshComponent()
{
	return Weapon;
}

USkeletalMeshComponent* AMetropiaCharacter::GetCharacterOutlineMeshComponent() const
{
	return CharacterOutline;
}

UMetropiaVisionVignetteComponent* AMetropiaCharacter::GetVisionVignetteComponent() const
{
	return VisionVignetteComponent;
}

void AMetropiaCharacter::ClearEquippedWeaponMesh()
{
	if (!HasAuthority())
	{
		return;
	}

	EquippedWeaponVisualState.WeaponMesh = nullptr;
	EquippedWeaponVisualState.AttachSocketName = MetropiaCharacterWeapon::DefaultWeaponSocketName;
	EquippedWeaponVisualState.RelativeTransform = FTransform::Identity;
	EquippedWeaponVisualState.bHasWeaponMesh = false;

	ApplyEquippedWeaponMesh(nullptr, EquippedWeaponVisualState.AttachSocketName, EquippedWeaponVisualState.RelativeTransform);
	ForceNetUpdate();
}

void AMetropiaCharacter::SetRangedAiming(bool bInRangedAiming)
{
	if (bIsRangedAiming == bInRangedAiming)
	{
		UpdateMouseBeamEnabled();
		RefreshCombatMoveSpeed();
		return;
	}

	bIsRangedAiming = bInRangedAiming;
	UpdateMouseBeamEnabled();
	RefreshCombatMoveSpeed();

	if (HasAuthority())
	{
		ForceNetUpdate();
	}
}

void AMetropiaCharacter::SetCombatReloading(bool bInCombatReloading)
{
	if (bIsCombatReloading == bInCombatReloading)
	{
		RefreshCombatMoveSpeed();
		return;
	}

	bIsCombatReloading = bInCombatReloading;
	RefreshCombatMoveSpeed();

	if (HasAuthority())
	{
		ForceNetUpdate();
	}
}

float AMetropiaCharacter::GetCombatMoveAnimationPlayRate() const
{
	if (bIsCombatReloading)
	{
		return FMath::Max(0.f, ReloadingMoveAnimationPlayRateMultiplier);
	}

	if (bIsRangedAiming)
	{
		return FMath::Max(0.f, RangedAimMoveAnimationPlayRateMultiplier);
	}

	return 1.f;
}

void AMetropiaCharacter::ApplyEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName, const FTransform& RelativeTransform)
{
	if (!IsValid(Weapon))
	{
		return;
	}

	const bool bHasWeaponMesh = IsValid(InWeaponMesh);
	const FName SocketName = AttachSocketName.IsNone() ? MetropiaCharacterWeapon::DefaultWeaponSocketName : AttachSocketName;

	Weapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
	Weapon->SetSkeletalMesh(InWeaponMesh);
	Weapon->SetRelativeTransform(RelativeTransform);
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Weapon->SetVisibility(bHasWeaponMesh, true);
	Weapon->SetHiddenInGame(!bHasWeaponMesh, true);

	if (MouseBeamComponent)
	{
		UpdateMouseBeamEnabled();
	}
}

void AMetropiaCharacter::OnRep_EquippedWeaponVisualState()
{
	ApplyEquippedWeaponMesh(
		EquippedWeaponVisualState.bHasWeaponMesh ? EquippedWeaponVisualState.WeaponMesh : nullptr,
		EquippedWeaponVisualState.AttachSocketName,
		EquippedWeaponVisualState.RelativeTransform);
}

void AMetropiaCharacter::OnRep_RangedAiming()
{
	UpdateMouseBeamEnabled();
	RefreshCombatMoveSpeed();
}

void AMetropiaCharacter::OnRep_CombatReloading()
{
	RefreshCombatMoveSpeed();
}

void AMetropiaCharacter::UpdateMouseBeamEnabled()
{
	if (MouseBeamComponent)
	{
		MouseBeamComponent->SetBeamEnabled(EquippedWeaponVisualState.bHasWeaponMesh && bIsRangedAiming);
	}
}

void AMetropiaCharacter::RefreshCombatMoveSpeed()
{
	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	if (!IsValid(MovementComponent))
	{
		return;
	}

	if (CachedCombatBaseRunSpeed <= 0.f)
	{
		CachedCombatBaseRunSpeed = CombatBaseRunSpeed > 0.f
			? CombatBaseRunSpeed
			: MovementComponent->MaxWalkSpeed;
	}

	const float BaseRunSpeed = CombatBaseRunSpeed > 0.f ? CombatBaseRunSpeed : CachedCombatBaseRunSpeed;
	float SpeedMultiplier = 1.f;
	if (bIsCombatReloading)
	{
		SpeedMultiplier = ReloadingMoveSpeedMultiplier;
	}
	else if (bIsRangedAiming)
	{
		SpeedMultiplier = RangedAimMoveSpeedMultiplier;
	}

	MovementComponent->MaxWalkSpeed = FMath::Max(0.f, BaseRunSpeed * FMath::Max(0.f, SpeedMultiplier));
}

void AMetropiaCharacter::UpdateRangedAimCameraOffset(float DeltaTime)
{
	if (!bEnableRangedAimCameraOffset || !IsLocallyControlled())
	{
		return;
	}

	FVector WorldOffset = FVector::ZeroVector;
	if (bIsRangedAiming)
	{
		GetRangedAimCameraWorldOffset(WorldOffset);
	}

	if (USpringArmComponent* SpringArmComponent = GetRangedAimCameraSpringArmComponent())
	{
		if (!bHasRangedAimCameraOriginalSpringArmTargetOffset)
		{
			RangedAimCameraOriginalSpringArmTargetOffset = SpringArmComponent->TargetOffset;
			bHasRangedAimCameraOriginalSpringArmTargetOffset = true;
		}

		const FVector TargetOffset = RangedAimCameraOriginalSpringArmTargetOffset + WorldOffset;
		const FVector NewOffset = RangedAimCameraInterpolationSpeed > 0.f
			? FMath::VInterpTo(SpringArmComponent->TargetOffset, TargetOffset, DeltaTime, RangedAimCameraInterpolationSpeed)
			: TargetOffset;

		SpringArmComponent->TargetOffset = NewOffset;
		return;
	}

	USceneComponent* CameraOffsetComponent = GetRangedAimCameraOffsetComponent();
	if (!CameraOffsetComponent)
	{
		return;
	}

	if (!bHasRangedAimCameraOriginalRelativeLocation)
	{
		RangedAimCameraOriginalRelativeLocation = CameraOffsetComponent->GetRelativeLocation();
		bHasRangedAimCameraOriginalRelativeLocation = true;
	}

	FVector RelativeOffset = WorldOffset;
	if (const USceneComponent* ParentComponent_ = CameraOffsetComponent->GetAttachParent())
	{
		RelativeOffset = ParentComponent_->GetComponentTransform().InverseTransformVectorNoScale(WorldOffset);
	}

	const FVector TargetLocation = RangedAimCameraOriginalRelativeLocation + RelativeOffset;
	const FVector CurrentLocation = CameraOffsetComponent->GetRelativeLocation();
	const FVector NewLocation = RangedAimCameraInterpolationSpeed > 0.f
		? FMath::VInterpTo(CurrentLocation, TargetLocation, DeltaTime, RangedAimCameraInterpolationSpeed)
		: TargetLocation;

	CameraOffsetComponent->SetRelativeLocation(NewLocation);
}

bool AMetropiaCharacter::GetRangedAimCameraWorldOffset(FVector& OutWorldOffset) const
{
	OutWorldOffset = FVector::ZeroVector;

	if (!IsLocallyControlled() || RangedAimCameraOffsetDistance <= 0.f)
	{
		return false;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		return false;
	}

	FVector TargetLocation = FVector::ZeroVector;
	FHitResult CursorHit;
	bool bHasTargetLocation = PlayerController->GetHitResultUnderCursor(RangedAimCameraTraceChannel.GetValue(), true, CursorHit);
	if (bHasTargetLocation)
	{
		TargetLocation = CursorHit.bBlockingHit ? CursorHit.ImpactPoint : CursorHit.TraceEnd;
	}
	else
	{
		FVector MouseWorldLocation = FVector::ZeroVector;
		FVector MouseWorldDirection = FVector::ZeroVector;
		if (PlayerController->DeprojectMousePositionToWorld(MouseWorldLocation, MouseWorldDirection)
			&& !FMath::IsNearlyZero(MouseWorldDirection.Z))
		{
			const float DistanceToActorPlane = (GetActorLocation().Z - MouseWorldLocation.Z) / MouseWorldDirection.Z;
			if (DistanceToActorPlane > 0.f)
			{
				TargetLocation = MouseWorldLocation + MouseWorldDirection * DistanceToActorPlane;
				bHasTargetLocation = true;
			}
		}
	}

	if (!bHasTargetLocation)
	{
		return false;
	}

	FVector Direction = TargetLocation - GetActorLocation();
	Direction.Z = 0.f;

	if (!Direction.Normalize())
	{
		return false;
	}

	OutWorldOffset = Direction * RangedAimCameraOffsetDistance;
	return true;
}

USpringArmComponent* AMetropiaCharacter::GetRangedAimCameraSpringArmComponent()
{
	if (RangedAimCameraSpringArmComponent.IsValid())
	{
		return RangedAimCameraSpringArmComponent.Get();
	}

	if (UCameraComponent* CameraComponent = FindComponentByClass<UCameraComponent>())
	{
		for (USceneComponent* ParentComponent_ = CameraComponent->GetAttachParent();
			ParentComponent_;
			ParentComponent_ = ParentComponent_->GetAttachParent())
		{
			if (USpringArmComponent* SpringArmComponent = Cast<USpringArmComponent>(ParentComponent_))
			{
				RangedAimCameraSpringArmComponent = SpringArmComponent;
				bHasRangedAimCameraOriginalSpringArmTargetOffset = false;
				return SpringArmComponent;
			}
		}
	}

	return nullptr;
}

USceneComponent* AMetropiaCharacter::GetRangedAimCameraOffsetComponent()
{
	if (RangedAimCameraOffsetComponent.IsValid())
	{
		return RangedAimCameraOffsetComponent.Get();
	}

	if (UCameraComponent* CameraComponent = FindComponentByClass<UCameraComponent>())
	{
		RangedAimCameraOffsetComponent = CameraComponent;
		bHasRangedAimCameraOriginalRelativeLocation = false;
		return CameraComponent;
	}

	return nullptr;
}

/**
 * @brief 좌측 상단 맵 이름 갱신함수
 */
void AMetropiaCharacter::RefreshMapText()
{
	AMetropiaPlayerController* pc = UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(this);
	if (!pc)
	{
		return;
	}
	
	AMetropiaDungeonPlayerState* ps = pc->GetPlayerState<AMetropiaDungeonPlayerState>();
	if (!ps)
	{
		return;
	}
	
	AMetropiaBattleBoardPlatformActor* platformActor = ps->GetCurrentLocationData().nodeActor;
	if (!platformActor)
	{
		return;
	}
	
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_SetText_TextBlock_Map(
	GetOwner(), 
	FText::FromString(platformActor->GetNodeData().AreaName));		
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

void AMetropiaCharacter::OnHit_Implementation(AActor* SourceActor, AActor* TargetActor)
{
	// IMetropiaCombatInterface::OnHit_Implementation(SourceActor, TargetActor);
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

void AMetropiaCharacter::OnNoiseDetected_Implementation(ENoiseType noiseType, const FSubwayLocationData& emitLocation)
{
	UE_LOG(LogTemp, Warning, TEXT("OnNoiseDetected_Implementation : Noise Detected !!!! %s"), *GetName());
}

/**
 * @brief 목표 카메라 설정 값을 설정하는 함수
 * @author 이성호
 * @param Profile 목표 카메라 세팅 값
 */
void AMetropiaCharacter::ApplyCameraProfile(const FMetropiaCameraProfile& Profile)
{
	CaptureCameraDefaults(); // 아직 기본값이 없으면 지연 캐싱 ( 복귀 기준점 확보 )

	TargetArmLength = Profile.TargetArmLength;
	TargetCameraRotation = Profile.CameraRotation;
	TargetFOV = Profile.FOV;
	CameraBlendSpeed = Profile.BlendSpeed;
}

/**
 * @brief 캐싱된 값으로 카메라를 되돌린다.
 * @author 이성호
 */
void AMetropiaCharacter::RestoreDefaultCameraProfile()
{
	CaptureCameraDefaults(); // 기본값이 아직 없으면 캐싱 후 복귀

	TargetArmLength = DefaultArmLength;
	TargetCameraRotation = DefaultCameraRotation;
	TargetFOV = DefaultFOV;
	CameraBlendSpeed = DefaultCameraBlendSpeed;
}

/**
 * @brief 기본 카메라 값( 스프링암 거리/회전, 카메라 FOV )을 1회 캐싱한다.
 * @details 스프링암/카메라는 블루프린트에서 생성되므로 조준 카메라와 동일하게 동적으로 탐색한다.
 *          컴포넌트가 아직 준비되지 않았다면 캐싱하지 않고, 이후 호출 시점에 다시 시도한다.
 */
void AMetropiaCharacter::CaptureCameraDefaults()
{
	if (bHasCapturedCameraDefaults)
	{
		return;
	}

	USpringArmComponent* SpringArm = GetRangedAimCameraSpringArmComponent(); // 스프링암 가져오는 함수라 재활용
	UCameraComponent* FollowCamera = GetFollowCameraComponent();
	if (!SpringArm || !FollowCamera)
	{
		return;
	}

	// 돌아올 기본값 설정
	DefaultArmLength = SpringArm->TargetArmLength;
	DefaultCameraRotation = SpringArm->GetRelativeRotation();
	DefaultFOV = FollowCamera->FieldOfView;
	DefaultCameraBlendSpeed = CameraBlendSpeed;

	// 초기화
	TargetArmLength = DefaultArmLength;
	TargetCameraRotation = DefaultCameraRotation;
	TargetFOV = DefaultFOV;

	// 캐싱 여부
	bHasCapturedCameraDefaults = true;
}

UCameraComponent* AMetropiaCharacter::GetFollowCameraComponent()
{
	if (FollowCameraComponent.IsValid())
	{
		return FollowCameraComponent.Get();
	}

	if (UCameraComponent* CameraComponent = FindComponentByClass<UCameraComponent>())
	{
		FollowCameraComponent = CameraComponent;
		return CameraComponent;
	}

	return nullptr;
}

void AMetropiaCharacter::UpdateCameraProfile(float DeltaTime)
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (!bHasCapturedCameraDefaults)
	{
		CaptureCameraDefaults();
		if (!bHasCapturedCameraDefaults)
		{
			return; // 컴포넌트가 아직 준비되지 않음
		}
	}

	USpringArmComponent* SpringArm = GetRangedAimCameraSpringArmComponent();
	UCameraComponent* FollowCamera = GetFollowCameraComponent();
	if (!SpringArm || !FollowCamera)
	{
		return;
	}

	SpringArm->TargetArmLength = FMath::FInterpTo(
		SpringArm->TargetArmLength,
		TargetArmLength,
		DeltaTime,
		CameraBlendSpeed);

	SpringArm->SetRelativeRotation(
		FMath::RInterpTo(
			SpringArm->GetRelativeRotation(),
			TargetCameraRotation,
			DeltaTime,
			CameraBlendSpeed));

	FollowCamera->SetFieldOfView(
		FMath::FInterpTo(
			FollowCamera->FieldOfView,
			TargetFOV,
			DeltaTime,
			CameraBlendSpeed));
}

void AMetropiaCharacter::SetGenericTeamId(const FGenericTeamId& TeamID)
{
	MyTeamID = TeamID; 
}

FGenericTeamId AMetropiaCharacter::GetGenericTeamId() const
{ 
	return MyTeamID;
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
 * @authors 이성호
 * @details 미니맵을 로컬에서 사용하년 표현물이므로 로컬 플레이어만 통과시킨다.
 */
void AMetropiaCharacter::TryCreateBattleBoardMap()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (!IsValid(BattleBoardMap))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaCharacter::TryCreateBattleBoardMap : BattleBoardMapComponent is nullptr"));
		return;
	}

	AMetropiaDungeonGameState* gs = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (!gs)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaCharacter::TryCreateBattleBoardMap : GameState is not AMetropiaDungeonGameState"));
		return;
	}
	AMetropiaBattleBoardMapManagerActor* mapManager = gs->GetBattleBoardMapManager();
	if (!mapManager)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaCharacter::TryCreateBattleBoardMap : mapManager is nullptr"));
		return;
	}
	mapManager->EnsureInitialized(); // 클라이언트 : 매니저 플랫폼 수집 호출
	
	BattleBoardMap->EnsureLocalMiniMapReady(this);
}
