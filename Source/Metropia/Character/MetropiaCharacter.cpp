/*
* [260929] 사망 연출 컨트롤러 타입을 CombatDeathEffectController로 변경
* @date 2026-09-29
* [260929] 사망 흑백 연출 컴포넌트 생성 및 접근 함수 추가
* [260929] 서버 사망 확정 후 플레이어 컨트롤러의 사망 연출 시작
* @date 2026-09-29
*/
/**
 * @class : 캐릭터 시스템을 구현하기 위한 클래스
 * @authors : 이창진
*/

#include "MetropiaCharacter.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/BrushComponent.h"
#include "Engine/BlockingVolume.h"
#include "EngineUtils.h"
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
#include "Metropia/Components/Combat/CombatDeathEffectController.h"
#include "Metropia/Components/Character/MetropiaWorldMinimapComponent.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardMapComponent.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"
#include "Metropia/Components/Character/MetropiaNoiseComponent.h"
#include "Metropia/Components/Character/MetropiaMouseBeam.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Metropia/Vision/MetropiaVisionVignetteComponent.h"
#include "Metropia/Vision/MetropiaDeathGrayscaleComponent.h"
#include "Metropia/Vision/MetropiaHitVignetteComponent.h"
#include "Metropia/Components/Character/MetropiaHitBlurComponent.h"
#include "Metropia/Vision/MetropiaHitDofComponent.h"
#include "Metropia/Vision/MetropiaLensFlareComponent.h"
#include "Metropia/Components/Character/MetropiaRollFxComponent.h"
#include "Metropia/Components/Character/MetropiaCameraDeadZoneComponent.h"
#include "Metropia/Components/Character/MetropiaJustDodgeComponent.h"
#include "Metropia/Components/Character/MetropiaSlowMotionComponent.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/UI/Character/MetropiaStaminaThrottleBar.h"
#include "Components/WidgetComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace MetropiaCharacterWeapon
{
	const FName DefaultWeaponSocketName(TEXT("WeaponHandSocket"));
}

AMetropiaCharacter::AMetropiaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// 프레임 드랍(큰 DeltaTime)으로 텔레포트/보드 이동 직후 등에서 얇은 바닥(Plane)을
	// 스치듯 통과하는 것을 막기 위해 CCD를 켠다. CharacterMovementComponent의 일반적인
	// Walking/Falling 스윕과는 별개로, 물리 엔진 레벨에서 한 번 더 관통을 방지하는 안전장치다.
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetUseCCD(true);
	}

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
	MouseBeamComponent = CreateDefaultSubobject<UMetropiaMouseBeam>("MouseBeamComponent");
	MouseBeamComponent->SetWeaponComponent(Weapon);
	CombatMouseChasingComponent = CreateDefaultSubobject<UMetropiaCombatMouseChasing>("CombatMouseChasingComponent");

	// 캐릭터 발밑을 따라다니는 조준판. MouseAim만 막고 나머지 채널은 전부 무시한다. ( KAN-795 )
	MouseAimPlaneComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("MouseAimPlaneComponent"));
	MouseAimPlaneComponent->SetupAttachment(GetCapsuleComponent());
	MouseAimPlaneComponent->SetCollisionProfileName(TEXT("MouseAimOnly"));
	MouseAimPlaneComponent->SetGenerateOverlapEvents(false);
	MouseAimPlaneComponent->SetCanEverAffectNavigation(false);
	MouseAimPlaneComponent->SetHiddenInGame(true);
	MouseAimPlaneComponent->SetUsingAbsoluteRotation(true);
	CameraDeadZoneComponent = CreateDefaultSubobject<UMetropiaCameraDeadZoneComponent>("CameraDeadZoneComponent"); // ( 260918 : KAN-723 )
	RoutingRangeComponent = CreateDefaultSubobject<UMetropiaRoutingRangeComponent>("RoutingRangeComponent");
	VisionVignetteComponent = CreateDefaultSubobject<UMetropiaVisionVignetteComponent>("VisionVignetteComponent");
	DeathGrayscaleComponent = CreateDefaultSubobject<UMetropiaDeathGrayscaleComponent>("DeathGrayscaleComponent");
	HitVignetteComponent = CreateDefaultSubobject<UMetropiaHitVignetteComponent>("HitVignetteComponent");
	HitBlurComponent = CreateDefaultSubobject<UMetropiaHitBlurComponent>("HitBlurComponent");
	HitDofComponent = CreateDefaultSubobject<UMetropiaHitDofComponent>("HitDofComponent");
	LensFlareComponent = CreateDefaultSubobject<UMetropiaLensFlareComponent>("LensFlareComponent");
	RollFxComponent = CreateDefaultSubobject<UMetropiaRollFxComponent>("RollFxComponent");
	JustDodgeComponent = CreateDefaultSubobject<UMetropiaJustDodgeComponent>("JustDodgeComponent");
	SlowMotionComponent = CreateDefaultSubobject<UMetropiaSlowMotionComponent>("SlowMotionComponent");

	if (CombatComponent)
	{
		CombatComponent->SetWeaponComponent(Weapon);
	}
}

void AMetropiaCharacter::PostInitProperties()
{
	Super::PostInitProperties();

	if (bEnableOccludedSilhouette)
	{
		GetMesh()->SetRenderCustomDepth(true);
		GetMesh()->SetCustomDepthStencilValue(OccludedSilhouetteStencilValue);
		Weapon->SetRenderCustomDepth(true);
		Weapon->SetCustomDepthStencilValue(OccludedSilhouetteStencilValue);

		// 아웃라인 메시가 메인 메시보다 살짝 부풀려져 있어, 실루엣 테두리에서
		// SceneDepth(아웃라인)가 CustomDepth(메인 메시)보다 앞에 잡혀 자기 자신을
		// 가려짐으로 오판하는 문제를 막기 위해 같은 스텐실 값을 부여한다.
		CharacterOutline->SetRenderCustomDepth(true);
		CharacterOutline->SetCustomDepthStencilValue(OccludedSilhouetteStencilValue);
	}
}

void AMetropiaCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, EquippedWeaponVisualState);
	DOREPLIFETIME(ThisClass, bIsRangedAiming);
	DOREPLIFETIME(ThisClass, bIsCombatReloading);
	DOREPLIFETIME(ThisClass, bIsRunning);
	DOREPLIFETIME(ThisClass, bIsFireAimPose);
}

/**
 * @note TAG : 보드 미니맵 생성 시도 지점 ( BeginPlay, PossessedBy, OnRep_PlayerState 총 3곳에서 시도함 )
 */
void AMetropiaCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (MouseAimPlaneComponent)
	{
		// 크기와 높이는 BP에서 캡슐·수치를 바꿀 수 있으니 여기서 맞춘다.
		const float CapsuleHalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 0.f;
		MouseAimPlaneComponent->SetBoxExtent(FVector(MouseAimPlaneHalfExtent, MouseAimPlaneHalfExtent, 1.f));
		MouseAimPlaneComponent->SetRelativeLocation(FVector(0.f, 0.f, -(CapsuleHalfHeight + MouseAimPlaneDepthBelowFeet)));

		// 레벨에 남아 있는 고정 높이 조준판(Floor_BlockVolume 등)은 끈다. 켜 두면 지하에서
		// 커서가 캐릭터 위쪽의 그 판에 먼저 맞아 캐릭터 조준판까지 내려오지 못한다. ( KAN-795 )
		for (TActorIterator<ABlockingVolume> It(GetWorld()); It; ++It)
		{
			UPrimitiveComponent* VolumeCollision = It->GetBrushComponent();
			if (VolumeCollision && VolumeCollision->GetCollisionProfileName() == FName(TEXT("MouseAimOnly")))
			{
				VolumeCollision->SetCollisionResponseToChannel(ECC_MouseAim, ECR_Ignore);
			}
		}
	}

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
	
	// MoveSpeedMultiplier 변경 감지
	BindMoveSpeedAttribute();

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

	InitializeThrottleBarStamina(); // 머리 위 스로틀(스태미나) 바를 소유 캐릭터에 연결 ( 260720 : 강성근 )

	// 스폰 직후 위치가 확정되기 전에 중력으로 먼저 낙하하지 않도록 잠깐 꺼둔다.
	// SetPhysicsDelyTimer가 PhysicsDelaySeconds 뒤에 다시 1.0으로 되돌린다.
	// if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	// {
	// 	MovementComponent->GravityScale = 0.0f;
	// }

	// SetPhysicsDelyTimer();
}

// BP에 추가된 WidgetComponent(ThrottleBarStamina)의 위젯을 찾아 이 캐릭터를 소유자로 지정한다 ( 260720 : 강성근 )
void AMetropiaCharacter::InitializeThrottleBarStamina()
{
	TArray<UWidgetComponent*> WidgetComponents;
	GetComponents(WidgetComponents);

	for (UWidgetComponent* WidgetComp : WidgetComponents)
	{
		if (!WidgetComp || WidgetComp->GetFName() != TEXT("ThrottleBarStamina"))
		{
			continue;
		}

		// 서버(비렌더)에서는 위젯이 생성되지 않아 null이 반환될 수 있음
		if (UMetropiaStaminaThrottleBar* ThrottleBar = Cast<UMetropiaStaminaThrottleBar>(WidgetComp->GetWidget()))
		{
			ThrottleBar->SetOwnerCharacter(this);
		}
		break;
	}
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
	UpdateStamina(DeltaTime);
	UpdateFireAimPose(DeltaTime);
	UpdateSkyAimRecoil(DeltaTime);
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

UMetropiaDeathGrayscaleComponent* AMetropiaCharacter::GetDeathGrayscaleComponent() const
{
	return DeathGrayscaleComponent;
}

UMetropiaHitVignetteComponent* AMetropiaCharacter::GetHitVignetteComponent() const
{
	return HitVignetteComponent;
}

UMetropiaHitBlurComponent* AMetropiaCharacter::GetHitBlurComponent() const
{
	return HitBlurComponent;
}

UMetropiaHitDofComponent* AMetropiaCharacter::GetHitDofComponent() const
{
	return HitDofComponent;
}

UMetropiaCameraDeadZoneComponent* AMetropiaCharacter::GetCameraDeadZoneComponent() const
{
	return CameraDeadZoneComponent;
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

float AMetropiaCharacter::AdvanceFireAimPoseHold(float RemainingSeconds, float DeltaTime)
{
	// 바깥 Max는 홀드가 음수로 내려가는 것을, 안쪽 Max는 음수 DeltaTime에 홀드가 늘어나는 것을 막는다.
	return FMath::Max(0.f, RemainingSeconds - FMath::Max(0.f, DeltaTime));
}

bool AMetropiaCharacter::ComputeShouldUseAimPose(
	const bool bInRangedAiming, const bool bInFireAimPose, const bool bInSkyAimPose)
{
	// 셋 중 하나라도 켜져 있으면 총을 든 조준 자세다. 스킬로 하늘을 볼 때도 마찬가지다.
	return bInRangedAiming || bInFireAimPose || bInSkyAimPose;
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

void AMetropiaCharacter::BeginFireAimPose()
{
	// FireAimPoseHoldSeconds <= 0은 문서화된 비상 꺼짐 스위치다. 코드나 ABP를 건드리지 않고
	// 사격 조준 포즈 기능 전체를 끌 수 있어야 하므로, 상태를 건드리기 전에 조기 반환한다.
	if (FireAimPoseHoldSeconds <= 0.f)
	{
		return;
	}

	// 연사 중에도 자세가 끊기지 않도록 매 발마다 홀드를 리셋한다.
	FireAimPoseRemainingSeconds = FMath::Max(0.f, FireAimPoseHoldSeconds);

	if (bIsFireAimPose)
	{
		return;
	}

	bIsFireAimPose = true;
	if (HasAuthority())
	{
		ForceNetUpdate();
	}
}

void AMetropiaCharacter::UpdateFireAimPose(float DeltaTime)
{
	// 카운트다운은 권위(서버)와 예측(소유 클라)에서만 돌린다.
	// 시뮬레이티드 프록시는 복제된 bIsFireAimPose를 그대로 쓴다.
	if (!HasAuthority() && !IsLocallyControlled())
	{
		return;
	}

	FireAimPoseRemainingSeconds = AdvanceFireAimPoseHold(FireAimPoseRemainingSeconds, DeltaTime);

	const bool bNewFireAimPose = FireAimPoseRemainingSeconds > 0.f;
	if (bNewFireAimPose == bIsFireAimPose)
	{
		return;
	}

	bIsFireAimPose = bNewFireAimPose;
	if (HasAuthority())
	{
		ForceNetUpdate();
	}
}

bool AMetropiaCharacter::ShouldUseAimPose() const
{
	return ComputeShouldUseAimPose(bIsRangedAiming, bIsFireAimPose, bIsSkyAimPose);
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

void AMetropiaCharacter::SetRunning(bool bInRunning)
{
	if (bIsRunning == bInRunning)
	{
		RefreshCombatMoveSpeed();
		return;
	}

	bIsRunning = bInRunning;
	if (!bIsRunning)
	{
		TimeSinceLastStaminaConsumption = 0.f;
	}
	RefreshCombatMoveSpeed();

	if (HasAuthority())
	{
		ForceNetUpdate();
	}
}

bool AMetropiaCharacter::CanStartRunning() const
{
	return ComputeCanStartRunning(GetStamina(), bIsRangedAiming, bRunReentryLocked);
}

float AMetropiaCharacter::GetStamina() const
{
	return AttributeSet ? AttributeSet->GetStamina() : 0.f;
}

float AMetropiaCharacter::GetMaxStamina() const
{
	return AttributeSet ? AttributeSet->GetMaxStamina() : 0.f;
}

bool AMetropiaCharacter::CanAffordStaminaCost(float Cost) const
{
	return HasEnoughStamina(GetStamina(), Cost);
}

bool AMetropiaCharacter::TryConsumeStamina(float Amount)
{
	if (!AttributeSet || !HasEnoughStamina(AttributeSet->GetStamina(), Amount))
	{
		return false;
	}

	AttributeSet->SetStamina(AttributeSet->GetStamina() - Amount);
	TimeSinceLastStaminaConsumption = 0.f;
	return true;
}

void AMetropiaCharacter::OnRep_Running()
{
	RefreshCombatMoveSpeed();
}

bool AMetropiaCharacter::HasEnoughStamina(float CurrentStamina, float Cost)
{
	return CurrentStamina >= Cost;
}

bool AMetropiaCharacter::ShouldRegenerateStamina(float TimeSinceLastConsumption, float RegenDelaySeconds)
{
	return TimeSinceLastConsumption >= RegenDelaySeconds;
}

float AMetropiaCharacter::ApplyStaminaRegen(float CurrentStamina, float MaxStamina, float DeltaTime, float RegenRatePerSecond)
{
	return FMath::Clamp(CurrentStamina + DeltaTime * RegenRatePerSecond, 0.f, MaxStamina);
}

bool AMetropiaCharacter::ShouldUnlockRunReentry(float CurrentStamina, float MaxStamina, float ReentryThresholdPercent)
{
	return CurrentStamina >= MaxStamina * ReentryThresholdPercent - UE_KINDA_SMALL_NUMBER;
}

bool AMetropiaCharacter::ComputeCanStartRunning(float CurrentStamina, bool bIsAiming, bool bIsReentryLocked)
{
	return !bIsAiming && !bIsReentryLocked && CurrentStamina > 0.f;
}

float AMetropiaCharacter::ComputeCombatMoveSpeedMultiplier(
	bool bIsReloading,
	bool bIsAiming,
	bool bIsRunning,
	float ReloadMult,
	float AimMult,
	float RunMult,
	float WalkMult)
{
	if (bIsReloading)
	{
		return ReloadMult;
	}

	if (bIsAiming)
	{
		return AimMult;
	}

	if (bIsRunning)
	{
		return RunMult;
	}

	return WalkMult;
}

void AMetropiaCharacter::UpdateStamina(float DeltaTime)
{
	if (!AttributeSet || !HasAuthority())
	{
		return;
	}

	const bool bIsRolling = AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Rolling);

	if (bIsRunning)
	{
		AttributeSet->SetStamina(AttributeSet->GetStamina() - RunStaminaDrainPerSecond * DeltaTime);
		TimeSinceLastStaminaConsumption = 0.f;

		if (AttributeSet->GetStamina() <= 0.f)
		{
			bRunReentryLocked = true;

			FGameplayTagContainer RunningTags;
			RunningTags.AddTag(FMetropiaGameplayTags::Get().State_Running);
			AbilitySystemComponent->CancelAbilities(&RunningTags);
		}

		return;
	}

	if (bIsRolling)
	{
		TimeSinceLastStaminaConsumption = 0.f;
		return;
	}

	TimeSinceLastStaminaConsumption += DeltaTime;
	if (!ShouldRegenerateStamina(TimeSinceLastStaminaConsumption, StaminaRegenDelaySeconds))
	{
		return;
	}

	const float NewStamina = ApplyStaminaRegen(AttributeSet->GetStamina(), AttributeSet->GetMaxStamina(), DeltaTime, StaminaRegenPerSecond);
	AttributeSet->SetStamina(NewStamina);

	if (bRunReentryLocked && ShouldUnlockRunReentry(NewStamina, AttributeSet->GetMaxStamina(), RunReentryStaminaPercentThreshold))
	{
		bRunReentryLocked = false;
	}
}

float AMetropiaCharacter::GetCombatMoveAnimationPlayRate() const
{
	return FMath::Max(0.f, ComputeCombatMoveSpeedMultiplier(
		bIsCombatReloading,
		bIsRangedAiming,
		bIsRunning,
		ReloadingMoveAnimationPlayRateMultiplier,
		RangedAimMoveAnimationPlayRateMultiplier,
		RunMoveAnimationPlayRateMultiplier,
		WalkMoveAnimationPlayRateMultiplier));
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

void AMetropiaCharacter::NotifyWeaponFired()
{
	if (FiringMoveSlowDuration <= 0.f || FiringMoveSpeedMultiplier >= 1.f)
	{
		return;
	}

	const bool bWasSlowed = bIsFiringMoveSlowed;
	bIsFiringMoveSlowed = true;
	if (!bWasSlowed)
	{
		RefreshCombatMoveSpeed();
	}

	// 연사 중에는 발사마다 해제 시점을 뒤로 민다. 마지막 발 이후 FiringMoveSlowDuration이 지나면 원래 속도로 돌아온다.
	GetWorldTimerManager().SetTimer(FiringMoveSlowTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bIsFiringMoveSlowed = false;
		RefreshCombatMoveSpeed();
	}), FiringMoveSlowDuration, false);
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
		CachedCombatBaseRunSpeed =
			CombatBaseRunSpeed > 0.f
			? CombatBaseRunSpeed
			: MovementComponent->MaxWalkSpeed;
	}

	const float BaseRunSpeed =
		CombatBaseRunSpeed > 0.f
		? CombatBaseRunSpeed
		: CachedCombatBaseRunSpeed;

	// 기존 걷기 / 달리기 / 조준 / 재장전 배율
	const float CombatMoveSpeedMultiplier =
		ComputeCombatMoveSpeedMultiplier(
			bIsCombatReloading,
			bIsRangedAiming,
			bIsRunning,
			ReloadingMoveSpeedMultiplier,
			RangedAimMoveSpeedMultiplier,
			RunMoveSpeedMultiplier,
			WalkMoveSpeedMultiplier);

	// 사격 직후에는 더 느린 쪽을 쓴다. 조준/재장전이 이미 더 느리면 그대로 둔다. ( KAN-794 )
	const float EffectiveCombatMoveSpeedMultiplier = bIsFiringMoveSlowed
		? FMath::Min(CombatMoveSpeedMultiplier, FiringMoveSpeedMultiplier)
		: CombatMoveSpeedMultiplier;

	// GAS에서 관리하는 버프 / 디버프 배율
	const float GASMoveSpeedMultiplier =
		AttributeSet
		? AttributeSet->GetMoveSpeedMultiplier()
		: 1.0f;

	MovementComponent->MaxWalkSpeed =
		FMath::Max(
			0.0f,
			BaseRunSpeed
			* FMath::Max(0.0f, EffectiveCombatMoveSpeedMultiplier)
			* FMath::Max(0.0f, GASMoveSpeedMultiplier));

	UE_LOG(
		LogTemp,
		Display,
		TEXT(
			"[MoveSpeed] Base=%.2f CombatMult=%.2f GASMult=%.2f Result=%.2f"),
		BaseRunSpeed,
		CombatMoveSpeedMultiplier,
		GASMoveSpeedMultiplier,
		MovementComponent->MaxWalkSpeed);
}

void AMetropiaCharacter::UpdateRangedAimCameraOffset(float DeltaTime)
{
	// 카메라는 보는 사람에게만 의미가 있다.
	if (!IsLocallyControlled())
	{
		return;
	}

	// 데드존은 조준 밀기와 독립이다. bEnableRangedAimCameraOffset을 꺼도 데드존은 살아 있어야 한다.
	// 그래서 조준 밀기 가드보다 앞에서 계산한다. ( 260918 : KAN-723 )
	FVector DeadZoneOffset = FVector::ZeroVector;
	if (CameraDeadZoneComponent)
	{
		DeadZoneOffset = CameraDeadZoneComponent->UpdateAndGetCameraWorldOffset(DeltaTime);
	}

	FVector WorldOffset = FVector::ZeroVector;
	if (bEnableRangedAimCameraOffset && bIsRangedAiming)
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
		// 보간 대상은 조준분만이다. 여기에 데드존까지 넣으면 직전 프레임의 데드존 오프셋이
		// TargetOffset에 남아 있어 보간의 시작점이 오염된다.
		const FVector NewOffset = RangedAimCameraInterpolationSpeed > 0.f
			? FMath::VInterpTo(SpringArmComponent->TargetOffset - CachedDeadZoneOffset, TargetOffset, DeltaTime, RangedAimCameraInterpolationSpeed)
			: TargetOffset;

		SpringArmComponent->TargetOffset = NewOffset + DeadZoneOffset;
		CachedDeadZoneOffset = DeadZoneOffset;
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

	// 오프셋 거리를 0으로 둬서 조준 카메라 밀기를 끈 경우는 여기서만 막는다.
	// 방향 자체는 카메라 쉐이크도 쓰므로 GetRangedAimWorldDirection에는 이 가드를 두지 않는다. ( 260908 : KAN-603 )
	if (RangedAimCameraOffsetDistance <= 0.f)
	{
		return false;
	}

	FVector Direction = FVector::ZeroVector;
	if (!GetRangedAimWorldDirection(Direction))
	{
		return false;
	}

	OutWorldOffset = Direction * RangedAimCameraOffsetDistance;
	return true;
}

float AMetropiaCharacter::ComputeAimYawOffset(float ActorYaw, float DesiredAimYaw, float MaxOffsetDegrees)
{
	// 상한이 0 이하면 기능을 끈 것이다. 몸통 회전만으로 조준을 따라간다(예전 동작).
	if (MaxOffsetDegrees <= 0.f)
	{
		return 0.f;
	}

	// 단순 뺄셈을 쓰면 350도와 10도의 차이가 -340도로 나와 상체가 먼 길로 돌아간다.
	const float Delta = FMath::FindDeltaAngleDegrees(ActorYaw, DesiredAimYaw);

	return FMath::Clamp(Delta, -MaxOffsetDegrees, MaxOffsetDegrees);
}

float AMetropiaCharacter::GetAimYawOffset() const
{
	// 몸통 회전이 느려지는 것은 조준 중일 때뿐이다(UMetropiaCombatMouseChasing::ComputeFacingRotation).
	// 조준하지 않을 때는 어긋남이 없으므로 상체도 틀지 않는다.
	if (!bIsRangedAiming)
	{
		return 0.f;
	}

	FVector AimDirection = FVector::ZeroVector;
	if (!GetRangedAimWorldDirection(AimDirection))
	{
		return 0.f;
	}

	return ComputeAimYawOffset(GetActorRotation().Yaw, AimDirection.Rotation().Yaw, MaxAimYawOffsetDegrees);
}

bool AMetropiaCharacter::GetWeaponBarrelWorldYaw(float& OutYaw) const
{
	// 소켓 이름은 UMetropiaMouseBeam::MuzzleSocketName / MetropiaAnimNotify_PlaySocketEffect와 같아야 한다.
	static const FName MuzzleSocketName(TEXT("MuzzleSocket"));

	if (!IsValid(Weapon) || !Weapon->DoesSocketExist(MuzzleSocketName))
	{
		return false;
	}

	// 총열 "축"은 소켓 회전이 정확하다. 다만 "부호"가 무기마다 다르다(wp_002/wp_003은 180도 뒤집혀 있다).
	FVector BarrelForward = Weapon->GetSocketRotation(MuzzleSocketName).Vector();

	// 부호만 무기 원점 -> 총구 벡터에서 빌려 바로잡는다. 이 벡터 자체를 축으로 쓰면 안 된다.
	// 그립이 총열보다 아래·뒤에 있어 축이 위로 들려 있고(wp_002는 로컬 (-50,0,+32), 약 33도),
	// 무기가 기울면 그 수직 성분이 수평 투영으로 새어 들어가 yaw가 흔들린다.
	// 앞뒤를 가리는 데는 총열 성분이 압도적이라 부호 판정에는 이 벡터로 충분하다.
	const FVector OriginToMuzzle = Weapon->GetSocketLocation(MuzzleSocketName) - Weapon->GetComponentLocation();
	if (FVector::DotProduct(BarrelForward, OriginToMuzzle) < 0.0f)
	{
		BarrelForward = -BarrelForward;
	}

	// 총열이 수직에 가까우면 수평 방향을 정할 수 없다.
	if (FVector2D(BarrelForward.X, BarrelForward.Y).IsNearlyZero())
	{
		return false;
	}

	OutYaw = FMath::RadiansToDegrees(FMath::Atan2(BarrelForward.Y, BarrelForward.X));

	return true;
}

float AMetropiaCharacter::ClampAimPitchOffset(float PitchOffset, float MaxOffsetDegrees)
{
	// 상한이 0 이하면 기능을 끈 것이다.
	if (MaxOffsetDegrees <= 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(PitchOffset, -MaxOffsetDegrees, MaxOffsetDegrees);
}

FRotator AMetropiaCharacter::ComputeUpperBodyAimRotation(
	const FRotator& MeshRelativeRotation, const float YawOffsetDegrees, const float PitchOffsetDegrees)
{
	const FQuat MeshRotation = MeshRelativeRotation.Quaternion();

	// 액터 기준 축을 메시 로컬로 옮긴다. UnrotateVector가 그 방향이다.
	const FVector RightInMesh = MeshRotation.UnrotateVector(FVector::RightVector);
	const FVector UpInMesh = MeshRotation.UnrotateVector(FVector::UpVector);

	// 부호를 FRotator와 맞춘다. FRotator의 Pitch가 양수일 때 정면이 위로 가는 것과 같게
	// 하려면 오른쪽 축 기준으로는 음의 방향으로 돌려야 한다.
	const FQuat YawRotation(UpInMesh, FMath::DegreesToRadians(YawOffsetDegrees));
	const FQuat PitchRotation(RightInMesh, FMath::DegreesToRadians(-PitchOffsetDegrees));

	return (YawRotation * PitchRotation).Rotator();
}

FRotator AMetropiaCharacter::GetUpperBodyAimRotation() const
{
	const USkeletalMeshComponent* MeshComponent = GetMesh();
	const FRotator MeshRelativeRotation =
		MeshComponent ? MeshComponent->GetRelativeRotation() : FRotator::ZeroRotator;

	// 반동은 조준 각도 위에 얹는다. 쏘지 않는 동안에는 둘 다 0이라 영향이 없다.
	return ComputeUpperBodyAimRotation(
		MeshRelativeRotation,
		GetAimYawOffset() + SkyAimRecoilYaw,
		AimPitchOffset + SkyAimRecoilPitch);
}

float AMetropiaCharacter::DecayRecoil(const float Current, const float DeltaSeconds, const float RecoverySpeed)
{
	// 회복 속도가 없으면 반동을 남길 이유가 없다. 상체가 젖혀진 채로 굳는 것을 막는다.
	if (RecoverySpeed <= 0.f)
	{
		return 0.f;
	}

	return FMath::FInterpTo(Current, 0.f, DeltaSeconds, RecoverySpeed);
}

void AMetropiaCharacter::AddSkyAimRecoil(const float PitchKick, const float YawKick)
{
	SkyAimRecoilPitch += PitchKick;
	SkyAimRecoilYaw += YawKick;
}

void AMetropiaCharacter::ClearSkyAimRecoil()
{
	SkyAimRecoilPitch = 0.f;
	SkyAimRecoilYaw = 0.f;
}

void AMetropiaCharacter::UpdateSkyAimRecoil(const float DeltaTime)
{
	SkyAimRecoilPitch = DecayRecoil(SkyAimRecoilPitch, DeltaTime, SkyAimRecoilRecoverySpeed);
	SkyAimRecoilYaw = DecayRecoil(SkyAimRecoilYaw, DeltaTime, SkyAimRecoilRecoverySpeed);
}

float AMetropiaCharacter::ComputeStaminaRefund(const float Cost, const float Ratio)
{
	// 비율이 1을 넘으면 구를수록 스태미나가 늘어나고, 음수면 구르기 비용이 두 번 나간다. 둘 다 막는다.
	return FMath::Max(Cost, 0.f) * FMath::Clamp(Ratio, 0.f, 1.f);
}

void AMetropiaCharacter::RestoreStamina(const float Amount)
{
	if (!AttributeSet || Amount <= 0.f)
	{
		return;
	}

	// 최대치를 넘기면 다음 소모 때 한 번에 빠져 이상하게 보인다.
	AttributeSet->SetStamina(
		FMath::Min(AttributeSet->GetStamina() + Amount, AttributeSet->GetMaxStamina()));
}

void AMetropiaCharacter::StartJustDodgeInvulnerability()
{
	bJustDodgeInvulnerable = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		// 월드가 없으면 풀어 줄 타이머도 없다. 무적인 채로 굳는 것보다 낫다.
		bJustDodgeInvulnerable = false;
		return;
	}

	// 파괴된 액터에 쓰지 않도록 약참조로 묶는다. raw 람다는 타이머 매니저가 소유 객체를
	// 알지 못해(FTimerFunction의 GetBoundObject가 항상 null) 액터가 죽어도 그대로 호출된다.
	// 같은 파일의 SetPhysicsDelyTimer가 같은 이유로 이 패턴을 쓴다.
	// 연달아 저스트가 나면 타이머를 다시 건다. SetTimer가 기존 것을 알아서 지운다.
	World->GetTimerManager().SetTimer(
		JustDodgeInvulnerableTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this]() { bJustDodgeInvulnerable = false; }),
		FMath::Max(JustDodgeInvulnerableDuration, 0.01f),
		false);
}

void AMetropiaCharacter::OnJustDodgeSucceeded(const float RefundBase)
{
	StartJustDodgeInvulnerability();

	RestoreStamina(ComputeStaminaRefund(RefundBase, JustDodgeStaminaRefundRatio));

	if (SlowMotionComponent)
	{
		SlowMotionComponent->TriggerSlowMotion();
	}
}

void AMetropiaCharacter::SetSkyAimPitchOffset(float InPitchOffset)
{
	AimPitchOffset = ClampAimPitchOffset(InPitchOffset, MaxAimPitchOffsetDegrees);

	// 각도가 걸려 있는 동안은 조준 자세를 쓴다. 따로 플래그를 받지 않고 여기서 끌어내는 이유는,
	// 상체를 돌려 두고 조준 자세를 안 켜는 경우가 없기 때문이다. 호출부가 하나를 빼먹을 일이 없다.
	bIsSkyAimPose = !FMath::IsNearlyZero(AimPitchOffset);
}

float AMetropiaCharacter::ClampAimYawToVisual(float DesiredAimYaw) const
{
	// 조준 중이 아니면 몸통이 즉시 돌아가므로 어긋남이 없다. 자를 것도 없다.
	if (!bIsRangedAiming)
	{
		return DesiredAimYaw;
	}

	const float ActorYaw = GetActorRotation().Yaw;
	return ActorYaw + ComputeAimYawOffset(ActorYaw, DesiredAimYaw, MaxAimYawOffsetDegrees);
}

bool AMetropiaCharacter::GetMouseAimTargetLocation(FVector& OutTargetLocation, float AimHeightOffset) const
{
	OutTargetLocation = FVector::ZeroVector;

	if (!IsLocallyControlled())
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
		// 몸통 회전(UMetropiaCombatMouseChasing)·탄·레이저와 똑같은 조준점을 써야 한다.
		// 생 ImpactPoint를 쓰면 같은 커서인데도 상체만 다른 곳을 겨눠 총이 빗나가 보인다. ( 260917 )
		TargetLocation = UMetropiaMathLibrary::CalculateHybridAimPosition(CursorHit, GetActorLocation().Z, AimHeightOffset);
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

	OutTargetLocation = TargetLocation;
	return true;
}

bool AMetropiaCharacter::GetRangedAimWorldDirection(FVector& OutDirection) const
{
	OutDirection = FVector::ZeroVector;

	FVector TargetLocation = FVector::ZeroVector;
	const bool bHasTargetLocation = GetMouseAimTargetLocation(TargetLocation);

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

	OutDirection = Direction;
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

/**
 * @brief 물리 지연 실행
 * @author 이성호
 */
void AMetropiaCharacter::SetPhysicsDelyTimer()
{
	GetWorldTimerManager().SetTimer(
		PhysicsDeleyTimer,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
			{
				MovementComponent->GravityScale = 1.0f;
			}
		}),
		PhysicsDelaySeconds,
		false);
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

void AMetropiaCharacter::Die_Implementation(AActor* SourceActor)
{
	if (!HasAuthority() || !LifeStateComponent || LifeStateComponent->IsDead())
	{
		return;
	}

	LifeStateComponent->Die();
	if (LifeStateComponent->IsDead())
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
		{
			if (UCombatDeathEffectController* DeathController = PlayerController->FindComponentByClass<UCombatDeathEffectController>())
			{
				DeathController->StartDeathSlowdown();
			}
		}
	}
}

/**
 * @brief 피격 시 어빌리티를 일괄 취소할 때 살려둘 어빌리티를 식별하는 태그 목록.
 * @details KAN-364: UAbilitySystemComponent::CancelAbilities()는 ActivationOwnedTags가 아니라
 *          어빌리티의 AssetTags로 제외 여부를 판정한다. 따라서 여기에 태그를 넣는 것만으로는 부족하고,
 *          보호할 어빌리티 쪽에서도 같은 태그를 SetAssetTags()로 달아줘야 실제로 살아남는다.
 */
FGameplayTagContainer AMetropiaCharacter::GetHitAbilityCancelExclusionTags()
{
	FGameplayTagContainer ExcludedFromCancel;
	ExcludedFromCancel.AddTag(FMetropiaGameplayTags::Get().State_Reloading);
	return ExcludedFromCancel;
}

void AMetropiaCharacter::OnHit_Implementation(AActor* SourceActor, AActor* TargetActor)
{
	// 피격 시 FSM 규칙: 열려있는 인벤토리 UI는 닫는다(설정 UI는 이 경로에서 건드리지 않아 자동 제외).
	// 재장전은 피격과 무관하게 끝까지 진행되어야 한다 (KAN-187, KAN-364).
	if (AbilitySystemComponent)
	{
		const FGameplayTagContainer ExcludedFromCancel = GetHitAbilityCancelExclusionTags();
		AbilitySystemComponent->CancelAbilities(nullptr, &ExcludedFromCancel);
	}

	if (UMetropiaInventoryControllerComponent* InventoryController = UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(this))
	{
		InventoryController->CloseInventoryIfOpen();
	}

	if (HitVignetteComponent)
	{
		HitVignetteComponent->TriggerHitFlash();
	}

	if (HitBlurComponent)
	{
		HitBlurComponent->TriggerHitBlur();
	}

	// 피격 스택 DOF (KAN-710). 이 경로는 적이 맞았을 때도 지나가므로,
	// 플레이어만 걸러내는 일은 컴포넌트 안에서 한다.
	if (HitDofComponent)
	{
		HitDofComponent->AddHitStack();
	}
}

bool AMetropiaCharacter::IsInvulnerable_Implementation() const
{
	// 저스트 회피로 얻은 짧은 무적. MetropiaAttributeSet::PostGameplayEffectExecute가
	// 모든 속성 변경 전에 이 값을 보고 건너뛴다. 위장한 미믹 상자가 쓰는 것과 같은 경로다.
	return bJustDodgeInvulnerable;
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

void AMetropiaCharacter::BindMoveSpeedAttribute()
{
	if (!AbilitySystemComponent || !AttributeSet)
	{
		return;
	}

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
			AttributeSet->GetMoveSpeedMultiplierAttribute())
			.AddUObject(this, &ThisClass::OnMoveSpeedMultiplierChanged);
}

void AMetropiaCharacter::OnMoveSpeedMultiplierChanged(const FOnAttributeChangeData& Data)
{
	UE_LOG(
		LogTemp,
		Display,
		TEXT("[MoveSpeed] Multiplier Changed %.2f -> %.2f"),
		Data.OldValue,
		Data.NewValue);

	RefreshCombatMoveSpeed(); // 변경 갱신
}
