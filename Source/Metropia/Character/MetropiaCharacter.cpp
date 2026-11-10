/*
* [261106] 벽에 가려진 정도로 실루엣 밝기를 바꾸는 OccludedSilhouetteComponent 생성
* @date 2026-11-06
* [261029] 조준점이 MinAimDistance 원 안이어도 몸이 커서 쪽으로 돌도록 방향 유지를 몸 중심 바로 위(ScreenAimHoldDistance)로 한정
* @date 2026-10-29
* [261028] 조준점과 탄 방향 불일치로 고정 조준 기준 변경 취소, 기존 실제 총구 기준 복원
* [261028] 실제 총구 대신 캐릭터 고정 기준으로 조준 방향을 계산하여 팔 IK 결과의 되먹임 차단
* [261028] 근접 조준 각도 블렌드가 떨림 범위를 넓혀 해당 변경을 취소하고 기존 25도 전환 복원
* [261028] 근접 조준의 25도 방향 전환을 15~25도 연속 블렌드로 변경해 팔과 총의 경계 튐 완화
* @date 2026-10-28
* [261027] 조준 카메라 밀기 제거, 조준과 무관하게 커서 쪽으로 따라가는 카메라와 조준 FOV 줌 추가(KAN-1086)
* [261027] 조준점 밀어내기 원(MinAimDistance) 안에서는 마지막 방향 조준을 유지하고, 원 밖으로 나가면 바로 그쪽으로 조준(KAN-1074)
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
#include "Metropia/Animation/MetropiaAnimInstance.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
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
#include "Components/SceneCaptureComponent2D.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardMapComponent.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"
#include "Metropia/Components/Character/MetropiaNoiseComponent.h"
#include "Metropia/Components/Character/MetropiaMouseBeam.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Metropia/Vision/MetropiaVisionVignetteComponent.h"
#include "Metropia/Vision/MetropiaOccludedSilhouetteComponent.h"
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
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "HAL/IConsoleManager.h"

namespace MetropiaCharacterWeapon
{
	const FName DefaultWeaponSocketName(TEXT("WeaponHandSocket"));
}

// 성능 측정용. 외곽선 메시 비용을 재기 위한 비트 플래그: 1 그림자 끔, 2 레이트레이싱 제외, 4 숨김. 기본 0. ( 261019 )
static TAutoConsoleVariable<int32> CVarMetropiaOutlineExperiment(
	TEXT("Metropia.Perf.OutlineExperiment"),
	0,
	TEXT("성능 측정용 외곽선 메시 실험(비트): 1 그림자 끔, 2 레이트레이싱 제외, 4 숨김. BeginPlay에서만 읽는다."));

// 성능 측정용. 1이면 미니맵 씬 캡처의 매 프레임 촬영을 멈춘다(미니맵 담당자에게 넘길 비용 측정). 기본 0. ( 261019 )
static TAutoConsoleVariable<int32> CVarMetropiaDisableMinimapCapture(
	TEXT("Metropia.Perf.DisableMinimapCapture"),
	0,
	TEXT("성능 측정용: 1이면 미니맵 씬 캡처의 매 프레임 촬영을 멈춘다. BeginPlay에서만 읽는다."));

// 성능 측정용. 1이면 로컬 플레이어가 우클릭 없이 계속 조준 상태다(자동 측정에서 조준 중 비용을 잰다). ( 261016 )
static TAutoConsoleVariable<int32> CVarMetropiaForceRangedAim(
	TEXT("Metropia.Debug.ForceRangedAim"),
	0,
	TEXT("1이면 로컬 플레이어가 우클릭 없이 계속 조준 상태를 유지한다. 성능 측정용."));

// 조준한 채 구를 때 상체 각도가 어떻게 흘러가는지 프레임마다 남긴다. 착지 때 상체가 젖혀지는 문제를 다시 볼 때 켠다. ( KAN-967 )
static TAutoConsoleVariable<int32> CVarMetropiaRollAimLog(
	TEXT("Metropia.Debug.RollAimLog"),
	0,
	TEXT("1이면 조준 자세 동안 프레임마다 상체 pitch/yaw와 근접 조준 보정, 구르기 보류 여부를 로그로 남긴다."));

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

	// 근접 조준 숙임 곡선 기본값: 350cm에서 0, 30cm에서 1. 양 끝 탄젠트가 평평한 S자라 시작과 끝이 부드럽다. ( KAN-944 )
	if (FRichCurve* PitchCurve = NearAimPitchCurve.GetRichCurve())
	{
		for (const FVector2f& Key : { FVector2f(30.f, 1.f), FVector2f(350.f, 0.f) })
		{
			const FKeyHandle Handle = PitchCurve->AddKey(Key.X, Key.Y);
			PitchCurve->SetKeyInterpMode(Handle, RCIM_Cubic);
			PitchCurve->SetKeyTangentMode(Handle, RCTM_User);
			PitchCurve->GetKey(Handle).ArriveTangent = 0.f;
			PitchCurve->GetKey(Handle).LeaveTangent = 0.f;
		}
	}
	CameraDeadZoneComponent = CreateDefaultSubobject<UMetropiaCameraDeadZoneComponent>("CameraDeadZoneComponent"); // ( 260918 : KAN-723 )
	RoutingRangeComponent = CreateDefaultSubobject<UMetropiaRoutingRangeComponent>("RoutingRangeComponent");
	VisionVignetteComponent = CreateDefaultSubobject<UMetropiaVisionVignetteComponent>("VisionVignetteComponent");
	OccludedSilhouetteComponent = CreateDefaultSubobject<UMetropiaOccludedSilhouetteComponent>("OccludedSilhouetteComponent"); // ( 261106 )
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

	RefreshWeaponTickState();

	// 성능 측정용: 외곽선 메시 비용을 따로 재려고 둔다. 기본 0이면 아무것도 바꾸지 않는다. ( 261019 )
	if (const int32 OutlineExperiment = CVarMetropiaOutlineExperiment.GetValueOnGameThread(); OutlineExperiment != 0 && CharacterOutline)
	{
		if (OutlineExperiment & 1) { CharacterOutline->SetCastShadow(false); }
		if (OutlineExperiment & 2) { CharacterOutline->bVisibleInRayTracing = false; CharacterOutline->MarkRenderStateDirty(); }
		if (OutlineExperiment & 4) { CharacterOutline->SetVisibility(false); }
	}

	// 성능 측정용: 미니맵 캡처가 매 프레임 장면을 다시 그리는 비용을 재려고 캡처만 멈춘다(미니맵 화면이 멈춘다). 기본 0. ( 261019 )
	if (CVarMetropiaDisableMinimapCapture.GetValueOnGameThread() != 0)
	{
		if (const UMetropiaWorldMinimapComponent* Minimap = FindComponentByClass<UMetropiaWorldMinimapComponent>())
		{
			if (Minimap->SceneCaptureComponent)
			{
				Minimap->SceneCaptureComponent->bCaptureEveryFrame = false;
				Minimap->SceneCaptureComponent->bCaptureOnMovement = false;
			}
		}
	}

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

	// 성능 측정용: 우클릭 없이 조준 상태를 유지한다. 자동 측정에서 조준 중 비용을 재기 위해 둔다. ( 261016 )
	if (CVarMetropiaForceRangedAim.GetValueOnGameThread() != 0 && IsLocallyControlled() && !bIsRangedAiming)
	{
		SetRangedAiming(true);
	}

	// FOV를 먼저 갱신한다. 커서 쪽 줌 이동이 이번 프레임 FOV로 계산돼야 줌과 이동이 한 프레임도 어긋나지 않는다. ( KAN-1086 )
	UpdateCameraProfile(DeltaTime);
	UpdateRangedAimCameraOffset(DeltaTime);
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

void AMetropiaCharacter::SetEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName)
{
	if (!HasAuthority())
	{
		return;
	}

	EquippedWeaponVisualState.WeaponMesh = InWeaponMesh;
	EquippedWeaponVisualState.AttachSocketName = AttachSocketName.IsNone() ? MetropiaCharacterWeapon::DefaultWeaponSocketName : AttachSocketName;
	EquippedWeaponVisualState.bHasWeaponMesh = IsValid(InWeaponMesh);

	ApplyEquippedWeaponMesh(
		EquippedWeaponVisualState.WeaponMesh,
		EquippedWeaponVisualState.AttachSocketName);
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
	EquippedWeaponVisualState.bHasWeaponMesh = false;

	ApplyEquippedWeaponMesh(nullptr, EquippedWeaponVisualState.AttachSocketName);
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

float AMetropiaCharacter::GetSecondsSinceFire() const
{
	const UWorld* World = GetWorld();
	if (!World || LastFireWorldSeconds < 0.0)
	{
		return TNumericLimits<float>::Max();
	}

	return static_cast<float>(World->GetTimeSeconds() - LastFireWorldSeconds);
}

void AMetropiaCharacter::BeginFireAimPose()
{
	// 홀드 기능을 꺼도 사격 시각은 남긴다. 레이저가 반동 구간을 알아야 한다. ( KAN-944 )
	if (const UWorld* World = GetWorld())
	{
		LastFireWorldSeconds = World->GetTimeSeconds();
	}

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

	// Shift만 누르고 서 있을 때는 달리기 상태여도 스태미너를 깎지 않는다. 실제로 수평 이동 중일 때만 소모한다. ( 261109 )
	constexpr float RunStaminaDrainMinSpeed = 10.f;
	const bool bIsActuallyMoving = GetVelocity().SizeSquared2D() > FMath::Square(RunStaminaDrainMinSpeed);

	if (bIsRunning && bIsActuallyMoving)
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
	// 가득 찬 동안에도 매 프레임 같은 값을 쓰면 GAS가 변경 알림을 보내 스태미나 바가 텍스트를 다시 만든다.
	// 바는 현재 값만 보고 그리므로, 값이 같을 때 건너뛰어도 화면은 같다. ( 261016 )
	if (NewStamina != AttributeSet->GetStamina() || !UMetropiaMathLibrary::ArePlayerOptimizationsEnabled())
	{
		AttributeSet->SetStamina(NewStamina);
	}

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

void AMetropiaCharacter::ApplyEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName)
{
	if (!IsValid(Weapon))
	{
		return;
	}

	const bool bHasWeaponMesh = IsValid(InWeaponMesh);
	// 무기별 소켓에 그대로 붙인다(소켓 위치가 곧 무기 위치). 소켓이 없으면 공용 소켓으로 붙인다. ( 261022 : KAN-1031 )
	FName SocketName = AttachSocketName.IsNone() ? MetropiaCharacterWeapon::DefaultWeaponSocketName : AttachSocketName;
	if (GetMesh() && !GetMesh()->DoesSocketExist(SocketName))
	{
		SocketName = MetropiaCharacterWeapon::DefaultWeaponSocketName;
	}

	Weapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
	Weapon->SetSkeletalMesh(InWeaponMesh);
	Weapon->SetRelativeTransform(FTransform::Identity);
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Weapon->SetVisibility(bHasWeaponMesh, true);
	Weapon->SetHiddenInGame(!bHasWeaponMesh, true);

	if (MouseBeamComponent)
	{
		UpdateMouseBeamEnabled();
	}

	RefreshWeaponTickState();
}

void AMetropiaCharacter::RefreshWeaponTickState()
{
	if (!IsValid(Weapon))
	{
		return;
	}

	// 무기 메시는 애님 클래스가 없어 포즈가 바뀌지 않는다. 그런데도 매 프레임 포즈 계산과 본 갱신을 돌고 있었다.
	// 본체 소켓에 붙어 있으므로 위치는 본체 본이 갱신될 때 따라간다. 애님이 있거나 물리로 떨어질 때만 틱한다. ( 261019 )
	const bool bNeedsTick = Weapon->GetAnimInstance() != nullptr || Weapon->IsSimulatingPhysics()
		|| !UMetropiaMathLibrary::ArePlayerOptimizationsEnabled();
	Weapon->SetComponentTickEnabled(bNeedsTick);
}

void AMetropiaCharacter::OnRep_EquippedWeaponVisualState()
{
	ApplyEquippedWeaponMesh(
		EquippedWeaponVisualState.bHasWeaponMesh ? EquippedWeaponVisualState.WeaponMesh : nullptr,
		EquippedWeaponVisualState.AttachSocketName);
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

	// 데드존은 커서 따라가기와 독립이다. bEnableCursorFollowCamera를 꺼도 데드존은 살아 있어야 한다.
	// 그래서 조준 밀기 가드보다 앞에서 계산한다. ( 260918 : KAN-723 )
	FVector DeadZoneOffset = FVector::ZeroVector;
	if (CameraDeadZoneComponent)
	{
		DeadZoneOffset = CameraDeadZoneComponent->UpdateAndGetCameraWorldOffset(DeltaTime);
	}

	// 조준 중 조준 방향으로 미는 기능은 없앴다. 조준과 상관없이 커서 쪽 화면을 보여 준다. ( 261027 : KAN-1086 )
	// 커서 따라가기분만 보간한다. 커서 쪽 줌 이동은 지금 FOV에 맞춰 바로 더해야 줌이 처음부터 커서를 향한다.
	// (함께 보간하면 FOV보다 늦게 따라와 "중앙으로 확대되다가 커서로 이동"처럼 보였다.) ( 261027 : KAN-1086 )
	FVector ZoomOffset = FVector::ZeroVector;
	const FVector WorldOffset = ComputeCursorFollowCameraOffset(ZoomOffset);

	if (USpringArmComponent* SpringArmComponent = GetRangedAimCameraSpringArmComponent())
	{
		if (!bHasRangedAimCameraOriginalSpringArmTargetOffset)
		{
			RangedAimCameraOriginalSpringArmTargetOffset = SpringArmComponent->TargetOffset;
			bHasRangedAimCameraOriginalSpringArmTargetOffset = true;
		}

		const FVector TargetOffset = RangedAimCameraOriginalSpringArmTargetOffset + WorldOffset;
		// 보간 대상은 커서 따라가기분만이다. 여기에 데드존까지 넣으면 직전 프레임의 데드존 오프셋이
		// TargetOffset에 남아 있어 보간의 시작점이 오염된다.
		const FVector NewOffset = CursorFollowInterpSpeed > 0.f
			? FMath::VInterpTo(SpringArmComponent->TargetOffset - CachedDeadZoneOffset - CachedZoomOffset, TargetOffset, DeltaTime, CursorFollowInterpSpeed)
			: TargetOffset;

		SpringArmComponent->TargetOffset = NewOffset + DeadZoneOffset + ZoomOffset;
		CachedDeadZoneOffset = DeadZoneOffset;
		CachedZoomOffset = ZoomOffset;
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
	FVector RelativeZoomOffset = ZoomOffset;
	if (const USceneComponent* ParentComponent_ = CameraOffsetComponent->GetAttachParent())
	{
		RelativeOffset = ParentComponent_->GetComponentTransform().InverseTransformVectorNoScale(WorldOffset);
		RelativeZoomOffset = ParentComponent_->GetComponentTransform().InverseTransformVectorNoScale(ZoomOffset);
	}

	const FVector TargetLocation = RangedAimCameraOriginalRelativeLocation + RelativeOffset;
	const FVector CurrentLocation = CameraOffsetComponent->GetRelativeLocation() - CachedZoomOffset;
	const FVector NewLocation = CursorFollowInterpSpeed > 0.f
		? FMath::VInterpTo(CurrentLocation, TargetLocation, DeltaTime, CursorFollowInterpSpeed)
		: TargetLocation;

	CameraOffsetComponent->SetRelativeLocation(NewLocation + RelativeZoomOffset);
	CachedZoomOffset = RelativeZoomOffset;
}

FVector AMetropiaCharacter::ComputeCursorFollowCameraOffset(FVector& OutZoomOffset)
{
	OutZoomOffset = FVector::ZeroVector;
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	// 조준 FOV 줌 배율 k(지금 FOV 화면 폭 / 기본 FOV 화면 폭). 조준하지 않으면 1. ( 261027 : KAN-1086 )
	float ZoomRatio = 1.f;
	if (bZoomTowardCursor && BlendedProfileFOV > 0.f)
	{
		if (const UCameraComponent* FollowCamera = GetFollowCameraComponent())
		{
			const float BaseTan = FMath::Tan(FMath::DegreesToRadians(BlendedProfileFOV * 0.5f));
			const float CurrentTan = FMath::Tan(FMath::DegreesToRadians(FollowCamera->FieldOfView * 0.5f));
			if (BaseTan > KINDA_SMALL_NUMBER && CurrentTan > KINDA_SMALL_NUMBER)
			{
				ZoomRatio = CurrentTan / BaseTan;
			}
		}
	}
	const bool bFollow = bEnableCursorFollowCamera && CursorFollowStrength > 0.f;
	const bool bZoom = !FMath::IsNearlyEqual(ZoomRatio, 1.f, 1.e-3f);
	if ((!bFollow && !bZoom) || !PlayerController)
	{
		LastCursorFollowCameraOffset = FVector::ZeroVector;
		LastCursorZoomCameraOffset = FVector::ZeroVector;
		return LastCursorFollowCameraOffset;
	}

	// 커서가 창 밖이면 마지막 값을 유지한다. 바로 0으로 돌리면 창을 벗어날 때마다 화면이 확 돌아온다.
	float MouseX = 0.f;
	float MouseY = 0.f;
	int32 ViewportX = 0;
	int32 ViewportY = 0;
	PlayerController->GetViewportSize(ViewportX, ViewportY);
	if (!PlayerController->GetMousePosition(MouseX, MouseY) || ViewportX <= 0 || ViewportY <= 0)
	{
		OutZoomOffset = LastCursorZoomCameraOffset;
		return LastCursorFollowCameraOffset;
	}

	// 화면 점을 캐릭터 높이의 바닥 평면에 내린다.
	const float PlaneZ = GetActorLocation().Z;
	auto ProjectToPlane = [PlayerController, PlaneZ](const float ScreenX, const float ScreenY, FVector& OutPoint)
	{
		FVector Origin, Direction;
		if (!PlayerController->DeprojectScreenPositionToWorld(ScreenX, ScreenY, Origin, Direction) || FMath::IsNearlyZero(Direction.Z))
		{
			return false;
		}
		const float Along = (PlaneZ - Origin.Z) / Direction.Z;
		if (Along <= 0.f)
		{
			return false;
		}
		OutPoint = Origin + Direction * Along;
		return true;
	};

	FVector CenterPoint, CursorPoint;
	if (!ProjectToPlane(ViewportX * 0.5f, ViewportY * 0.5f, CenterPoint) || !ProjectToPlane(MouseX, MouseY, CursorPoint))
	{
		OutZoomOffset = LastCursorZoomCameraOffset;
		return LastCursorFollowCameraOffset;
	}

	// 화면 중앙 → 커서의 바닥 거리는 카메라가 평행이동해도 변하지 않는다. 그래서 따라간 만큼 다시 밀리지 않는다.
	// 줌 중이면 같은 커서라도 바닥 거리가 k배로 줄어 있으므로, 줌 전 기준 거리로 되돌려 쓴다(줌 때문에 따라가기가 줄지 않게).
	FVector BaseDelta = (CursorPoint - CenterPoint) / ZoomRatio;
	BaseDelta.Z = 0.f;

	FVector Offset = FVector::ZeroVector;

	// 커서 따라가기: 화면 가운데 데드존 안이면 정중앙. 밖이면 데드존 경계를 넘은 만큼만 따라간다(경계에서 0부터 이어진다).
	const FVector2D ScreenDelta = FVector2D(MouseX - ViewportX * 0.5f, MouseY - ViewportY * 0.5f) / (ViewportY * 0.5f);
	const float ScreenDistance = ScreenDelta.Size();
	if (bFollow && ScreenDistance > CursorFollowDeadZone && ScreenDistance > KINDA_SMALL_NUMBER)
	{
		const float BeyondDeadZone = (ScreenDistance - CursorFollowDeadZone) / ScreenDistance;
		Offset = BaseDelta * (BeyondDeadZone * CursorFollowStrength);
		if (CursorFollowMaxDistance > 0.f)
		{
			Offset = Offset.GetClampedToMaxSize(CursorFollowMaxDistance);
		}
	}

	// 커서 쪽으로 줌: 줌으로 화면이 k배 좁아진 만큼 카메라를 커서 쪽으로 옮겨, 커서 아래 지점이 화면에서 제자리에 있게 한다.
	// 필요한 이동 = (1 - k) x 줌 전 커서 거리. 조준하지 않으면 k=1이라 0이다. 데드존·최대 거리 제한을 받지 않는다. ( KAN-1086 )
	if (bZoom)
	{
		OutZoomOffset = BaseDelta * (1.f - ZoomRatio);
	}

	LastCursorFollowCameraOffset = Offset;
	LastCursorZoomCameraOffset = OutZoomOffset;
	return Offset;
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
	FVector BarrelForward = FVector::ZeroVector;
	if (!GetWeaponBarrelWorldForward(BarrelForward))
	{
		return false;
	}

	// 총열이 수직에 가까우면 수평 방향을 정할 수 없다.
	if (FVector2D(BarrelForward.X, BarrelForward.Y).IsNearlyZero())
	{
		return false;
	}

	OutYaw = FMath::RadiansToDegrees(FMath::Atan2(BarrelForward.Y, BarrelForward.X));

	return true;
}

bool AMetropiaCharacter::GetWeaponBarrelWorldForward(FVector& OutForward) const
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

	OutForward = BarrelForward.GetSafeNormal();
	return !OutForward.IsNearlyZero();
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

float AMetropiaCharacter::ComputeNearAimPitch(const FVector& PivotLocation, const FVector& AimLocation, const float MaxDegrees)
{
	if (MaxDegrees <= 0.f)
	{
		return 0.f;
	}

	const float HorizontalDistance = FVector::Dist2D(PivotLocation, AimLocation);
	const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(AimLocation.Z - PivotLocation.Z, HorizontalDistance));
	return FMath::Clamp(Pitch, -MaxDegrees, MaxDegrees);
}

float AMetropiaCharacter::ComputeBarrelAimYaw(const FVector& PivotToTarget, const FVector& PivotToMuzzle, const FVector& BarrelForward)
{
	// 수평면 좌표: 앞 = 축→목표 방향, 옆 = 그것을 yaw +90도 돌린 방향(오른쪽). 양의 회전이 양의 yaw다.
	FVector Forward(PivotToTarget.X, PivotToTarget.Y, 0.f);
	if (!Forward.Normalize())
	{
		return 0.f;
	}
	const FVector Side(-Forward.Y, Forward.X, 0.f);

	constexpr float Unclamped = 180.f;
	return ComputeBarrelAimPitch(
		FVector::DotProduct(PivotToTarget, Forward), FVector::DotProduct(PivotToTarget, Side),
		FVector::DotProduct(PivotToMuzzle, Forward), FVector::DotProduct(PivotToMuzzle, Side),
		FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(BarrelForward, Side), FVector::DotProduct(BarrelForward, Forward))),
		Unclamped);
}

float AMetropiaCharacter::ComputeBarrelAimPitch(
	const float TargetForward, const float TargetUp,
	const float NeutralMuzzleForward, const float NeutralMuzzleUp, const float NeutralBarrelPitchDegrees,
	const float MaxDegrees)
{
	if (MaxDegrees <= 0.f)
	{
		return 0.f;
	}

	const float Distance = FMath::Sqrt(FMath::Square(TargetForward) + FMath::Square(TargetUp));
	if (Distance <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}

	// 총열 직선이 축에서 떨어진 거리(부호 포함) = cross(총열 방향, 총구 위치).
	const float BarrelRadians = FMath::DegreesToRadians(NeutralBarrelPitchDegrees);
	const float BarrelLineOffset = FMath::Cos(BarrelRadians) * NeutralMuzzleUp - FMath::Sin(BarrelRadians) * NeutralMuzzleForward;

	// 목표가 그 거리 원 안쪽이면 총열로 지날 수 없다. 가장 가까운 각도로 자른 뒤 상한이 막는다.
	const float TargetAngle = FMath::Atan2(TargetUp, TargetForward);
	const float LineOffsetAngle = FMath::Asin(FMath::Clamp(BarrelLineOffset / Distance, -1.f, 1.f));
	return FMath::Clamp(FMath::RadiansToDegrees(TargetAngle - LineOffsetAngle) - NeutralBarrelPitchDegrees, -MaxDegrees, MaxDegrees);
}

float AMetropiaCharacter::GetNearAimYawCorrection(const float AimYawOffset) const
{
	// 조준 Control Rig가 총구를 직접 맞추는 무기는 상체로 총열을 보정하지 않는다(서로 되먹임해 몸이 돌아간다). ( KAN-1031 )
	if (IsWeaponAimRigDriving())
	{
		return 0.f;
	}
	// 소켓 이름은 GetWeaponBarrelWorldYaw / UMetropiaMouseBeam::MuzzleSocketName과 같아야 한다.
	static const FName MuzzleSocketName(TEXT("MuzzleSocket"));
	const USkeletalMeshComponent* MeshComponent = GetMesh();
	FVector BarrelForward = FVector::ZeroVector;
	FVector Target = FVector::ZeroVector;
	if (!MeshComponent || MeshComponent->GetBoneIndex(UpperBodyAimPivotBoneName) == INDEX_NONE
		|| !GetWeaponBarrelWorldForward(BarrelForward))
	{
		return 0.f;
	}

	const FVector MuzzleLocation = Weapon->GetSocketLocation(MuzzleSocketName);
	if (!GetCurvedMuzzleAimLocation(MuzzleLocation, Target))
	{
		return 0.f;
	}

	// 지금 보이는 총열(이미 지난번 yaw만큼 돈 자세)이 목표를 지나려면 더 돌릴 양을 구해 지난번 값에 더한다.
	// 몸 중심 기준 몫(GetAimYawOffset)은 커서를 즉시 따라가고, 나머지 보정만 거른다. pitch 보정과 같은 구조다.
	const FVector PivotLocation = MeshComponent->GetBoneLocation(UpperBodyAimPivotBoneName);
	const float Delta = ComputeBarrelAimYaw(Target - PivotLocation, MuzzleLocation - PivotLocation, BarrelForward);
	const float CenterYaw = AimYawOffset + SkyAimRecoilYaw;
	const float MaxCorrection = FMath::Max(MaxNearAimYawCorrectionDegrees, 0.f);
	const float MeasuredCorrection = FMath::Clamp(LastAppliedUpperBodyYaw + Delta - CenterYaw, -MaxCorrection, MaxCorrection);

	const UWorld* World = GetWorld();
	const float DeltaSeconds = World ? World->GetDeltaSeconds() : 0.f;
	if (NearAimYawCorrectionFrame != GFrameCounter)
	{
		NearAimYawCorrection = StepNearAimCorrection(NearAimYawCorrection, MeasuredCorrection,
			NearAimYawCorrectionFrame + 1 < GFrameCounter, IsRollingForAimCorrection(), DeltaSeconds, NearAimPoseCorrectionSpeed);
	}
	NearAimYawCorrectionFrame = GFrameCounter;

	return NearAimYawCorrection;
}

float AMetropiaCharacter::ComputeDefaultNearAimPitchWeight(const float Distance)
{
	constexpr float NearDistance = 30.f;
	constexpr float FarDistance = 350.f;
	return FMath::SmoothStep(0.f, 1.f, FMath::Clamp((FarDistance - Distance) / (FarDistance - NearDistance), 0.f, 1.f));
}

float AMetropiaCharacter::ComputeCurvedAimPitch(const float FarPitch, const float FloorPitch, const float MaxDegrees, const float Weight)
{
	const float CurvedPitch = FMath::Lerp(FarPitch, -FMath::Max(MaxDegrees, 0.f), FMath::Clamp(Weight, 0.f, 1.f));
	return FMath::Max(CurvedPitch, FloorPitch);
}

float AMetropiaCharacter::ComputeNearAimMaxPitch(
	const float MaxDegrees, const float ExtraDegrees, const float MinDistance, const float StartDistance, const float Distance)
{
	const float Max = FMath::Max(MaxDegrees, 0.f);
	if (ExtraDegrees <= 0.f || StartDistance <= MinDistance)
	{
		return Max;
	}

	return Max + ExtraDegrees * (1.f - FMath::SmoothStep(MinDistance, StartDistance, Distance));
}

float AMetropiaCharacter::GetNearAimMaxPitchDegrees(const float Distance) const
{
	const float TargetMax = ComputeNearAimMaxPitch(
		MaxNearAimPitchDegrees, NearAimFinalLookDownDegrees, MinAimDistance, NearAimFinalLookDownDistance, Distance);

	// 숙임 비율과 같은 방식으로 거른다. 한동안 안 불렸으면 바로 잡고, 같은 프레임 두 번째 호출은 그대로 돌려준다.
	if (NearAimPitchWeightSpeed <= 0.f || SmoothedNearAimMaxPitchFrame + 1 < GFrameCounter)
	{
		SmoothedNearAimMaxPitch = TargetMax;
	}
	else if (SmoothedNearAimMaxPitchFrame != GFrameCounter)
	{
		const UWorld* World = GetWorld();
		SmoothedNearAimMaxPitch = FMath::FInterpTo(
			SmoothedNearAimMaxPitch, TargetMax, World ? World->GetDeltaSeconds() : 0.f, NearAimPitchWeightSpeed);
	}
	SmoothedNearAimMaxPitchFrame = GFrameCounter;

	return SmoothedNearAimMaxPitch;
}

float AMetropiaCharacter::EvaluateNearAimPitchWeight(const float Distance) const
{
	const FRichCurve* PitchCurve = NearAimPitchCurve.GetRichCurveConst();
	if (PitchCurve && PitchCurve->GetNumKeys() > 0)
	{
		return FMath::Clamp(PitchCurve->Eval(Distance), 0.f, 1.f);
	}

	return ComputeDefaultNearAimPitchWeight(Distance);
}

float AMetropiaCharacter::GetSmoothedNearAimPitchWeight(const float Distance) const
{
	const float TargetWeight = EvaluateNearAimPitchWeight(Distance);

	// 한동안 안 불렸으면(조준을 막 시작) 거르지 않고 바로 잡는다. 같은 프레임 두 번째 호출은 그대로 돌려준다.
	if (NearAimPitchWeightSpeed <= 0.f || SmoothedNearAimPitchWeightFrame + 1 < GFrameCounter)
	{
		SmoothedNearAimPitchWeight = TargetWeight;
	}
	else if (SmoothedNearAimPitchWeightFrame != GFrameCounter)
	{
		const UWorld* World = GetWorld();
		SmoothedNearAimPitchWeight = FMath::FInterpTo(
			SmoothedNearAimPitchWeight, TargetWeight, World ? World->GetDeltaSeconds() : 0.f, NearAimPitchWeightSpeed);
	}
	SmoothedNearAimPitchWeightFrame = GFrameCounter;

	return SmoothedNearAimPitchWeight;
}

bool AMetropiaCharacter::GetScreenAimDirection(const FVector& MuzzleLocation, const FVector& AimLocation, const FVector& CursorLocation, FVector& OutDirection, FVector* OutMuzzleDirection) const
{
	// 카메라->커서 광선이 총구 높이 평면을 지나는 점(화면에서 커서가 있는 곳).
	FVector ScreenPoint = CursorLocation;
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	FVector RayOrigin, RayDirection;
	if (PlayerController && UMetropiaMathLibrary::DeprojectCursorWithoutCameraShake(PlayerController, RayOrigin, RayDirection)
		&& !FMath::IsNearlyZero(RayDirection.Z))
	{
		const float Along = (MuzzleLocation.Z - RayOrigin.Z) / RayDirection.Z;
		if (Along > 0.f)
		{
			ScreenPoint = RayOrigin + RayDirection * Along;
		}
	}
	// 몸 중심 -> 화면상 커서 방향. 몸은 항상 이쪽으로 돈다. 커서가 몸 바로 위(아주 가까움)일 때만 마지막 방향을 쓴다.
	// 몸은 가까워도 계속 커서 쪽으로 돈다. 커서가 몸 중심 바로 위(ScreenAimHoldDistance 안)일 때만 방향을 정할 수 없어 마지막 방향을 쓴다.
	// 방향이 크게 바뀔 때는 아래에서 빠르게 돌려 반대쪽으로 확 꺾이지 않게 한다. ( 261023 : KAN-1031 )
	FVector BodyDirection = ScreenPoint - GetActorLocation();
	BodyDirection.Z = 0.f;
	const float HoldRadius = ScreenAimHoldDistance;
	// MinAimDistance 원 안이어도 몸은 커서 쪽으로 돈다. 커서가 몸 중심 바로 위(HoldRadius 안)일 때만 붙잡는다.
	// 원 안 전체를 붙잡으면 커서가 가까울 때 몸이 전혀 돌지 않았다. 몸을 지날 때는 아래 초당 540도 회전으로 넘어간다. ( 261029 )
	const bool bHold = BodyDirection.Size() < HoldRadius;
	if (bHold)
	{
		// 조준 중이 아니면 지금 정면을 붙잡는다. 원 안에서 우클릭해도 몸이 돌지 않는다. ( 261027 : KAN-1074 )
		// 조준 중에 밖에서 들어오면 마지막 조준 방향(LastScreenAimDirection)을 그대로 쓴다. 몸 정면은 아직 돌아오는 중일 수 있다.
		if (ScreenAimFrame != GFrameCounter && !IsRangedAiming())
		{
			LastScreenAimDirection = GetActorForwardVector().GetSafeNormal2D();
		}
		if (LastScreenAimDirection.IsNearlyZero())
		{
			LastScreenAimDirection = GetActorForwardVector().GetSafeNormal2D();
		}
		BodyDirection = LastScreenAimDirection;
	}
	BodyDirection.Normalize();

	// 원 밖으로 나가 방향이 크게 바뀌어도 한 번에 꺾지 않고 빠르게 돌려(초당 540도) 레이저가 끊겨 보이지 않게 한다.
	// 원 안에서 붙잡거나 원 밖으로 막 나온 프레임은 바로 그 방향으로 돈다(몸 회전은 탁 돌아도 된다). 팔은 애님 인스턴스에서 보간한다.
	// 한 프레임에 여러 번(몸/레이저/탄/리그) 불려도 한 번만 돌린다.
	if (ScreenAimFrame != GFrameCounter)
	{
		ScreenAimFrame = GFrameCounter;
		const bool bLeftHold = !bHold && bScreenAimWasHeld;
		bScreenAimWasHeld = bHold;
		if (SmoothedScreenAimDirection.IsNearlyZero() || bHold || bLeftHold)
		{
			SmoothedScreenAimDirection = BodyDirection;
		}
		else
		{
			const UWorld* World = GetWorld();
			const float Step = FMath::DegreesToRadians(540.f) * (World ? World->GetDeltaSeconds() : 0.f);
			const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(SmoothedScreenAimDirection, BodyDirection), -1.f, 1.f));
			SmoothedScreenAimDirection = Angle <= Step ? BodyDirection
				: FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(SmoothedScreenAimDirection, BodyDirection), Step / Angle).RotateVector(SmoothedScreenAimDirection).GetSafeNormal();
		}
		if (!bHold)
		{
			LastScreenAimDirection = BodyDirection;
		}
	}
	BodyDirection = SmoothedScreenAimDirection;
	OutDirection = BodyDirection;
	const bool bHeld = bHold;

	// 총구 -> 화면상 커서가 몸 방향과 크게 다르지 않으면 그쪽으로 쏴 레이저가 화면에서 커서를 정확히 지나게 한다.
	// 커서가 총구 옆/뒤로 들어오면(아주 가까움) 몸 방향 그대로 쭉 쏜다(총이 옆으로 꺾이지 않게).
	FVector MuzzleDirection = ScreenPoint - MuzzleLocation;
	MuzzleDirection.Z = 0.f;
	if (OutMuzzleDirection)
	{
		*OutMuzzleDirection = (!bHeld && MuzzleDirection.Normalize() && FVector::DotProduct(MuzzleDirection, BodyDirection) > FMath::Cos(FMath::DegreesToRadians(25.f)))
			? MuzzleDirection : BodyDirection;
	}
	return true;
}

bool AMetropiaCharacter::GetCurvedMuzzleAimLocation(const FVector& MuzzleLocation, FVector& OutTarget) const
{
	FVector AimLocation = FVector::ZeroVector;
	FVector CursorLocation = FVector::ZeroVector;
	if (!GetMouseAimTargetLocation(AimLocation, UMetropiaMathLibrary::DefaultAimHeightOffset, &CursorLocation))
	{
		return false;
	}

	OutTarget = AimLocation;
	const float CursorDistance = FVector::Dist2D(GetActorLocation(), CursorLocation);

	// 앞 벡터 모드(숙이지 않음): 거리와 상관없이 총구 높이에서 "화면상 커서" 쪽으로 수평으로 쭉 쏜다. 레이저와 탄이 모두 이 함수를 거친다.
	// 화면상 커서 = 카메라->커서 광선이 총구 높이를 지나는 점(P). 위에서 내려다보는 카메라라 바닥 커서나 가슴 높이 조준점 쪽으로 쏘면
	// 가까울수록 화면에서 커서와 다른 쪽을 가리켰다. P가 몸에 아주 가까우면(방향이 불안정) 마지막 방향을 유지한다. ( 261023 : KAN-1031 )
	if (!bBendUpperBodyForNearAim)
	{
		FVector Direction, MuzzleDirection;
		if (GetScreenAimDirection(MuzzleLocation, AimLocation, CursorLocation, Direction, &MuzzleDirection))
		{
			OutTarget = MuzzleLocation + MuzzleDirection * UMetropiaMathLibrary::CloseAimFarDistance;
			return true;
		}
		const float CloseBlendAlpha = UMetropiaMathLibrary::ComputeCloseAimBlendAlpha(CursorDistance, CloseAimRadius);
		OutTarget = ComputeForwardNearAimTarget(MuzzleLocation, AimLocation, GetActorForwardVector(), CloseBlendAlpha);
		return true;
	}

	const float Weight = GetSmoothedNearAimPitchWeight(CursorDistance);
	// 매 프레임 불러 거른 값이 이어지게 한다. 멀면 상한 그대로라 결과에 영향이 없다.
	const float MaxPitch = GetNearAimMaxPitchDegrees(CursorDistance);
	if (Weight <= 0.f || FMath::IsNearlyEqual(AimLocation.Z, CursorLocation.Z))
	{
		// 멀거나 커서 광선을 모르면(두 점이 같은 높이) 가슴 높이 조준점 그대로.
		return true;
	}

	// 마지막 순간에는 상한이 커져 조금 더 숙인다. 바닥 커서보다 가파르게는 안 가므로 레이저가 땅을 뚫지 않는다. ( KAN-944 )
	const float DesiredPitch = ComputeCurvedAimPitch(
		UMetropiaMathLibrary::PitchToward(MuzzleLocation, AimLocation),
		UMetropiaMathLibrary::PitchToward(MuzzleLocation, CursorLocation),
		MaxPitch,
		Weight);

	// 가슴 높이 조준점과 바닥 커서 지점은 같은 카메라→커서 광선 위에 있다. 그 직선을 총구 높이까지 늘려
	// 위쪽 끝으로 삼는다(그 점은 pitch 0). 둘 중 더 위를 보는 쪽까지 찾으면 원하는 각도가 항상 범위 안이다.
	const FVector MuzzleHeightPoint = CursorLocation
		+ (AimLocation - CursorLocation) * ((MuzzleLocation.Z - CursorLocation.Z) / (AimLocation.Z - CursorLocation.Z));
	const FVector HighPoint = UMetropiaMathLibrary::PitchToward(MuzzleLocation, AimLocation) >= 0.f ? AimLocation : MuzzleHeightPoint;

	// 목표는 늘 카메라→커서 광선 위에 있다. 그래서 레이저 끝은 화면상 항상 커서다. 이 성질을 깨는 보정을 여기 얹지 않는다.
	// (예전에 가까우면 몸과 평행하게 꺾던 보정은 끝점을 광선 밖으로 빼 레이저가 엉뚱한 곳을 가리켰다.) ( KAN-944 )
	UMetropiaMathLibrary::FindPointOnSegmentAtPitch(MuzzleLocation, CursorLocation, HighPoint, DesiredPitch, OutTarget);
	return true;
}

bool AMetropiaCharacter::GetMouseAimFacingLocation(FVector& OutFacingLocation) const
{
	FVector AimLocation = FVector::ZeroVector;
	FVector CursorLocation = FVector::ZeroVector;
	if (!GetMouseAimTargetLocation(AimLocation, UMetropiaMathLibrary::DefaultAimHeightOffset, &CursorLocation))
	{
		return false;
	}

	// 숙임 곡선과 같은 비율을 쓴다. 곡선이 0이 되는 거리부터는 예전과 똑같이 가슴 높이 조준점을 본다.
	// 거르지 않은 값을 쓴다. 몸통 방향이 프레임 순서에 따라 달라지지 않게 한다.
	const float NearWeight = EvaluateNearAimPitchWeight(FVector::Dist2D(GetActorLocation(), CursorLocation));
	OutFacingLocation = ComputeAimFacingLocation(AimLocation, CursorLocation, NearWeight);

	// 앞 벡터 모드: 몸은 레이저(총구 -> 화면상 커서)와 같은 방향을 본다. 가까워도 최대한 커서 쪽으로 돈다. ( 261023 : KAN-1031 )
	static const FName MuzzleSocketName(TEXT("MuzzleSocket"));
	FVector Direction;
	if (!bBendUpperBodyForNearAim && Weapon && Weapon->DoesSocketExist(MuzzleSocketName)
		&& GetScreenAimDirection(Weapon->GetSocketLocation(MuzzleSocketName), AimLocation, CursorLocation, Direction))
	{
		OutFacingLocation = GetActorLocation() + Direction * UMetropiaMathLibrary::CloseAimFarDistance;
		OutFacingLocation.Z = AimLocation.Z;
	}
	return true;
}

FVector AMetropiaCharacter::ComputeAimFacingLocation(const FVector& AimLocation, const FVector& CursorLocation, const float NearWeight)
{
	const float Weight = FMath::Clamp(NearWeight, 0.f, 1.f);
	return FVector(
		FMath::Lerp(AimLocation.X, CursorLocation.X, Weight),
		FMath::Lerp(AimLocation.Y, CursorLocation.Y, Weight),
		AimLocation.Z);
}

FVector AMetropiaCharacter::ComputeForwardNearAimTarget(
	const FVector& MuzzleLocation, const FVector& AimLocation, const FVector& Forward, const float CloseBlendAlpha)
{
	if (CloseBlendAlpha >= 1.f)
	{
		return AimLocation;
	}

	// 정면 벡터에 기울기가 섞여도 수평으로만 쏜다. 숙이지 않는 것이 이 모드의 목적이다.
	FVector ForwardDirection = FVector(Forward.X, Forward.Y, 0.f).GetSafeNormal();
	if (ForwardDirection.IsNearlyZero())
	{
		ForwardDirection = FVector::ForwardVector;
	}

	// 반경 가장자리 띠에서는 조준 방향과 섞는다. 경계에서 한 번에 바꾸면 레이저·탄이 툭 꺾인다.
	FVector Direction = ForwardDirection;
	if (CloseBlendAlpha > 0.f)
	{
		const FVector AimDirection = (AimLocation - MuzzleLocation).GetSafeNormal();
		const FVector Blended = FMath::Lerp(ForwardDirection, AimDirection, CloseBlendAlpha).GetSafeNormal();
		if (!Blended.IsNearlyZero())
		{
			Direction = Blended;
		}
	}
	return MuzzleLocation + Direction * UMetropiaMathLibrary::CloseAimFarDistance;
}

bool AMetropiaCharacter::IsWeaponAimRigDriving() const
{
	const USkeletalMeshComponent* MeshComponent = GetMesh();
	const UMetropiaAnimInstance* AnimInstance = MeshComponent ? Cast<UMetropiaAnimInstance>(MeshComponent->GetAnimInstance()) : nullptr;
	return AnimInstance && AnimInstance->IsWeaponAimRigDriving();
}

float AMetropiaCharacter::GetNearAimPitchDegrees() const
{
	// 앞 벡터 모드에서는 상체를 숙이지 않는다. ( 261019 )
	if (!bBendUpperBodyForNearAim)
	{
		return 0.f;
	}

	FVector AimLocation = FVector::ZeroVector;
	FVector CursorLocation = FVector::ZeroVector;
	if (!GetMouseAimTargetLocation(AimLocation, UMetropiaMathLibrary::DefaultAimHeightOffset, &CursorLocation))
	{
		return 0.f;
	}

	// 상체가 실제로 도는 축(스파인)과 총구로 계산해야 몸 각도와 레이저 각도가 맞는다.
	// 소켓 이름은 GetWeaponBarrelWorldYaw / UMetropiaMouseBeam::MuzzleSocketName과 같아야 한다.
	static const FName MuzzleSocketName(TEXT("MuzzleSocket"));
	const USkeletalMeshComponent* MeshComponent = GetMesh();
	FVector BarrelForward = FVector::ZeroVector;
	FVector LookLocation = AimLocation;
	FVector MuzzleLocation = FVector::ZeroVector;
	bool bHasBarrel = MeshComponent && MeshComponent->GetBoneIndex(UpperBodyAimPivotBoneName) != INDEX_NONE
		&& GetWeaponBarrelWorldForward(BarrelForward);
	if (bHasBarrel)
	{
		// 총구 위치는 이 함수 안에서 두 번 쓴다. 그 사이 자세가 안 바뀌므로 한 번만 읽는다. ( 261016 )
		MuzzleLocation = Weapon->GetSocketLocation(MuzzleSocketName);
		// 레이저/탄과 똑같은 점(곡선이 정한 각도로 커서 광선과 만나는 점)을 본다. 다른 점을 보면 총과 레이저가 갈라진다.
		bHasBarrel = GetCurvedMuzzleAimLocation(MuzzleLocation, LookLocation);
	}
	if (bHasBarrel)
	{
		const FVector PivotLocation = MeshComponent->GetBoneLocation(UpperBodyAimPivotBoneName);
		FVector AimForward = LookLocation - PivotLocation;
		AimForward.Z = 0.f;
		if (AimForward.Normalize())
		{
			// 지금 화면에 보이는 총열 직선(총구 위치, 총열 기울기)을 그대로 잰다. 이미 지난번 pitch만큼 숙인 자세다.
			// 이 직선이 목표를 지나려면 "얼마나 더" 돌려야 하는지(Delta)를 구해 지난번 값에 더한다.
			// 회전을 되돌려 "숙이기 전" 자세를 추정하면 안 된다. ABP가 spine_01_x에 준 회전이 Layered blend per bone
			// (블렌드 깊이 3)을 거치며 척추 위로 나뉘어 들어가, 축과 각도가 넘긴 값과 달라진다. 그 추정이 틀려
			// 몸이 레이저보다 더 숙였다. 지금 자세를 기준으로 더 돌릴 양만 구하면 그 가정 없이 "총열이 목표를 지나는" 곳에 수렴한다.
			const FVector PivotToMuzzle = MuzzleLocation - PivotLocation;
			const FVector PivotToLook = LookLocation - PivotLocation;
			const float LookForward = FVector::DotProduct(PivotToLook, AimForward);
			const float CurrentBarrelPitch = FMath::RadiansToDegrees(
				FMath::Atan2(BarrelForward.Z, FVector::DotProduct(BarrelForward, AimForward)));
			constexpr float Unclamped = 180.f;
			const float Delta = ComputeBarrelAimPitch(
				LookForward, PivotToLook.Z,
				FVector::DotProduct(PivotToMuzzle, AimForward), PivotToMuzzle.Z, CurrentBarrelPitch,
				Unclamped);

			// 결과를 "축→목표 각도(빠름) + 자세 보정(느림)"으로 나눠, 보정만 거른다.
			// 축→목표 각도는 커서를 즉시 따라가므로 레이저와 몸이 늦게 맞춰지지 않는다.
			// 보정은 자세가 정하는 값이라, 거르면 사격 반동 애니메이션이 총을 튕길 때 상체가 따라 움찔하지 않는다.
			const float LookPitch = FMath::RadiansToDegrees(FMath::Atan2(PivotToLook.Z, LookForward));
			constexpr float MaxPoseCorrection = 60.f;
			// 조준 Control Rig가 총구를 맞추는 무기는 자세 보정을 하지 않는다(숙이는 각도만 따른다). ( KAN-1031 )
			const float MeasuredCorrection = IsWeaponAimRigDriving() ? 0.f
				: FMath::Clamp(LastAppliedUpperBodyPitch + Delta - LookPitch, -MaxPoseCorrection, MaxPoseCorrection);

			// 조준을 막 시작했으면(지난 프레임에 안 쟀으면) 거르지 않고 바로 잡는다. 한 프레임에 두 번 불려도 한 번만 거른다.
			// 구르는 동안은 총열이 구르기 모션대로 뒹굴어 측정이 무의미하므로 구르기 전 값을 지킨다. ( KAN-967 )
			const UWorld* World = GetWorld();
			const float DeltaSeconds = World ? World->GetDeltaSeconds() : 0.f;
			if (NearAimPoseCorrectionFrame != GFrameCounter)
			{
				NearAimPoseCorrection = StepNearAimCorrection(NearAimPoseCorrection, MeasuredCorrection,
					NearAimPoseCorrectionFrame + 1 < GFrameCounter, IsRollingForAimCorrection(), DeltaSeconds, NearAimPoseCorrectionSpeed);
			}
			NearAimPoseCorrectionFrame = GFrameCounter;

			// 상한은 목표점을 정할 때 쓴 것과 같은 값이다(마지막 순간 추가 숙임 포함). 이미 이번 프레임에 걸렀으므로 그대로 읽힌다.
			const float MaxPitch = GetNearAimMaxPitchDegrees(FVector::Dist2D(GetActorLocation(), CursorLocation));
			return FMath::Clamp(LookPitch + NearAimPoseCorrection, -MaxPitch, MaxPitch);
		}
	}

	const FVector FallbackPivotLocation = GetActorLocation() + FVector(0.f, 0.f, NearAimPitchPivotHeight);
	return ComputeNearAimPitch(FallbackPivotLocation, LookLocation, MaxNearAimPitchDegrees);
}

float AMetropiaCharacter::StepNearAimCorrection(
	const float Current, const float Measured, const bool bRestart, const bool bHoldPose, const float DeltaSeconds, const float Speed)
{
	if (bHoldPose)
	{
		return Current;
	}

	return bRestart ? Measured : FMath::FInterpTo(Current, Measured, DeltaSeconds, Speed);
}

bool AMetropiaCharacter::ShouldHoldNearAimCorrection(const bool bHasRollingTag, const float RollMontageWeight)
{
	return bHasRollingTag || RollMontageWeight > 0.f;
}

bool AMetropiaCharacter::IsRollingForAimCorrection() const
{
	const bool bHasRollingTag = AbilitySystemComponent
		&& AbilitySystemComponent->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Rolling);

	// Montage_IsActive / Montage_IsPlaying은 블렌드 아웃이 시작되면 false라 쓸 수 없다. 인스턴스의 가중치를 직접 본다.
	float RollMontageWeight = 0.f;
	const UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (AnimInstance && RollMontageForAimHold.IsValid())
	{
		if (const FAnimMontageInstance* MontageInstance = AnimInstance->GetInstanceForMontage(RollMontageForAimHold.Get()))
		{
			RollMontageWeight = MontageInstance->GetWeight();
		}
	}

	return ShouldHoldNearAimCorrection(bHasRollingTag, RollMontageWeight);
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

	// 스킬의 하늘 조준이 걸려 있으면 그것이 우선이다. 아니면 조준 자세 동안 커서 높이를 따라 숙인다. ( KAN-944 )
	// 조준 자세가 아닐 때는 팔이 내려가 있어 상체를 숙이면 허리만 굽어 보이므로 틀지 않는다.
	const float BasePitch = !FMath::IsNearlyZero(AimPitchOffset)
		? AimPitchOffset
		: (ShouldUseAimPose() ? GetNearAimPitchDegrees() : 0.f);

	// 좌우도 같은 방식으로 실제 총열이 목표를 지나게 보정한다. 하늘 조준 스킬 중에는 하지 않는다. ( KAN-944 )
	// 몸 중심 기준 yaw는 보정 계산과 최종 값에 똑같이 쓴다. 그 사이 몸 방향/커서가 안 바뀌므로 한 번만 구한다. ( 261016 )
	const float CenterAimYaw = GetAimYawOffset();
	const float YawCorrection = FMath::IsNearlyZero(AimPitchOffset) && ShouldUseAimPose() ? GetNearAimYawCorrection(CenterAimYaw) : 0.f;

	// 반동은 조준 각도 위에 얹는다. 쏘지 않는 동안에는 둘 다 0이라 영향이 없다.
	// ABP가 이번 프레임 이 값으로 스파인을 돌린다. 다음 근접 보정 계산이 이 값에 "더 돌릴 양"을 더한다.
	LastAppliedUpperBodyPitch = BasePitch + SkyAimRecoilPitch;
	LastAppliedUpperBodyYaw = CenterAimYaw + SkyAimRecoilYaw + YawCorrection;

	if (CVarMetropiaRollAimLog.GetValueOnGameThread() != 0 && ShouldUseAimPose())
	{
		// 몸 방향(actorYaw)과 조준 방향(aimYaw)도 남긴다. 사격 순간 상체 yaw가 한 프레임 튀는 원인을 가르기 위해서다.
		FVector DebugAimDirection = FVector::ZeroVector;
		const float DebugAimYaw = GetRangedAimWorldDirection(DebugAimDirection) ? DebugAimDirection.Rotation().Yaw : 0.f;
		UE_LOG(LogTemp, Log, TEXT("[RollAim] frame=%llu hold=%d pitch=%.1f yaw=%.1f pitchCorr=%.1f yawCorr=%.1f center=%.2f actorYaw=%.2f aimYaw=%.2f fire=%d"),
			GFrameCounter, IsRollingForAimCorrection() ? 1 : 0, LastAppliedUpperBodyPitch, LastAppliedUpperBodyYaw,
			NearAimPoseCorrection, NearAimYawCorrection, CenterAimYaw, GetActorRotation().Yaw, DebugAimYaw, bIsFireAimPose ? 1 : 0);
	}

	return ComputeUpperBodyAimRotation(
		MeshRelativeRotation,
		LastAppliedUpperBodyYaw,
		LastAppliedUpperBodyPitch);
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

bool AMetropiaCharacter::GetMouseAimTargetLocation(
	FVector& OutTargetLocation, float AimHeightOffset, FVector* OutCursorLocation, float* OutUnpushedCursorDistance) const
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
	FVector CursorLocation = FVector::ZeroVector;
	FHitResult CursorHit;
	// 카메라 셰이크를 뺀 시점으로 커서를 읽는다. 사격 셰이크마다 상체/탄이 떨리지 않게 한다. ( KAN-944 )
	bool bHasTargetLocation = UMetropiaMathLibrary::GetCursorHitWithoutCameraShake(PlayerController, RangedAimCameraTraceChannel.GetValue(), CursorHit);
	if (bHasTargetLocation)
	{
		// 몸통 회전(UMetropiaCombatMouseChasing)·탄·레이저와 똑같은 조준점을 써야 한다.
		// 생 ImpactPoint를 쓰면 같은 커서인데도 상체만 다른 곳을 겨눠 총이 빗나가 보인다. ( 260917 )
		TargetLocation = UMetropiaMathLibrary::CalculateHybridAimPosition(CursorHit, GetActorLocation().Z, AimHeightOffset);

		// 근접 조준은 커서가 실제로 가리키는 지점을 겨눈다. 레이저가 그 지점에서 끝나야 한다. ( KAN-944 )
		CursorLocation = CursorHit.ImpactPoint;
	}
	else
	{
		FVector MouseWorldLocation = FVector::ZeroVector;
		FVector MouseWorldDirection = FVector::ZeroVector;
		if (UMetropiaMathLibrary::DeprojectCursorWithoutCameraShake(PlayerController, MouseWorldLocation, MouseWorldDirection)
			&& !FMath::IsNearlyZero(MouseWorldDirection.Z))
		{
			const float DistanceToActorPlane = (GetActorLocation().Z - MouseWorldLocation.Z) / MouseWorldDirection.Z;
			if (DistanceToActorPlane > 0.f)
			{
				TargetLocation = MouseWorldLocation + MouseWorldDirection * DistanceToActorPlane;
				CursorLocation = TargetLocation;
				bHasTargetLocation = true;
			}
		}
	}

	if (!bHasTargetLocation)
	{
		return false;
	}

	// 너무 가까운 커서는 겨누지 않는다. 몸통 회전/레이저/탄/상체가 모두 이 함수를 거치므로 한 곳에서 민다. ( KAN-944 )
	// 원 판정은 화면에서 골반(MinAimCircleBoneName) 중심 원으로 한다. 화면을 못 쓰면 예전처럼 발밑→바닥 커서 거리. ( 261027 : KAN-1074 )
	float UnpushedCursorDistance = FVector::Dist2D(GetActorLocation(), CursorLocation);
	const bool bScreenCircle = ComputeScreenMinAimDistance(PlayerController, UnpushedCursorDistance);
	if (OutUnpushedCursorDistance)
	{
		*OutUnpushedCursorDistance = UnpushedCursorDistance;
	}
	// 원 안에서는 커서 방향이 아니라 원 밖에 있던 마지막 방향으로 민다. 커서가 몸을 지나도 조준이 반대로 돌지 않고,
	// 원 밖으로 나가는 순간 그쪽으로 바로 바뀐다. ( 261027 : KAN-1074 )
	// 원 경계에 여유를 둔다. 한 번 밖으로 나가면 반지름보다 MinAimDistanceHysteresis만큼 더 들어와야 다시 안이다.
	// 여유가 없으면 막 나간 커서가 경계에서 안/밖을 오가며 레이저가 이전 방향으로 잠깐 튀었다. ( 261027 : KAN-1074 )
	const bool bWasInsideMinAim = bCursorInsideMinAim;
	const float EnterRadius = FMath::Max(MinAimDistance - FMath::Max(MinAimDistanceHysteresis, 0.f), 0.f);
	bCursorInsideMinAim = MinAimDistance > 0.f && UnpushedCursorDistance < (bWasInsideMinAim ? MinAimDistance : EnterRadius);

	// 원 안에서 밀어낼 방향 ( 261027 : KAN-1074 )
	// - 커서가 몸 중심 바로 위(ScreenAimHoldDistance 안)가 아니면: 원 안이어도 지금 커서 방향. 몸이 커서 쪽으로 돈다. ( 261029 )
	// - 몸 중심 바로 위이고 조준 중이 아니면: 지금 캐릭터 정면. 조준 중이면 마지막 커서 방향을 유지한다.
	if (!bCursorInsideMinAim || UnpushedCursorDistance >= ScreenAimHoldDistance)
	{
		const FVector OutsideDirection = FVector(CursorLocation.X - GetActorLocation().X, CursorLocation.Y - GetActorLocation().Y, 0.f).GetSafeNormal();
		if (!OutsideDirection.IsNearlyZero())
		{
			LastOutsideMinAimDirection = OutsideDirection;
		}
	}
	else if (!IsRangedAiming())
	{
		const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
		if (!Forward.IsNearlyZero())
		{
			LastOutsideMinAimDirection = Forward;
		}
	}
	if (!bScreenCircle || bCursorInsideMinAim)
	{
		// 화면 원 판정이면 바닥 거리와 상관없이 그 결과대로 민다(원 밖이면 밀지 않는다).
		PushAimOutOfMinDistance(GetActorLocation(), GetActorForwardVector(), MinAimDistance, TargetLocation, CursorLocation,
			LastOutsideMinAimDirection.IsNearlyZero() ? nullptr : &LastOutsideMinAimDirection, /*bForceInside=*/bScreenCircle);
	}

	OutTargetLocation = TargetLocation;
	if (OutCursorLocation)
	{
		*OutCursorLocation = CursorLocation;
	}
	return true;
}

void AMetropiaCharacter::PushAimOutOfMinDistance(
	const FVector& CenterLocation, const FVector& FallbackDirection, const float MinDistance,
	FVector& InOutAimLocation, FVector& InOutCursorLocation, const FVector* HoldDirection, const bool bForceInside)
{
	if (MinDistance <= 0.f)
	{
		return;
	}

	const FVector CenterToCursor(InOutCursorLocation.X - CenterLocation.X, InOutCursorLocation.Y - CenterLocation.Y, 0.f);
	const float Distance = CenterToCursor.Size();
	if (Distance >= MinDistance && !bForceInside)
	{
		return;
	}

	const FVector Hold = HoldDirection ? FVector(HoldDirection->X, HoldDirection->Y, 0.f).GetSafeNormal() : FVector::ZeroVector;
	FVector Direction = !Hold.IsNearlyZero() ? Hold
		: Distance > KINDA_SMALL_NUMBER
		? CenterToCursor / Distance
		: FVector(FallbackDirection.X, FallbackDirection.Y, 0.f).GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = FVector::ForwardVector;
	}

	const FVector Edge = CenterLocation + Direction * MinDistance;
	const FVector2D Slant = FVector2D(InOutAimLocation.X - InOutCursorLocation.X, InOutAimLocation.Y - InOutCursorLocation.Y)
		* FMath::Min(Distance / MinDistance, 1.f);

	InOutCursorLocation = FVector(Edge.X, Edge.Y, InOutCursorLocation.Z);
	InOutAimLocation = FVector(Edge.X + Slant.X, Edge.Y + Slant.Y, InOutAimLocation.Z);
}

bool AMetropiaCharacter::ComputeScreenMinAimDistance(const APlayerController* PlayerController, float& OutDistance) const
{
	if (MinAimDistance <= 0.f || !PlayerController || !PlayerController->PlayerCameraManager)
	{
		return false;
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PlayerController->GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	// 원 중심: 수평 위치는 액터 중심, 높이만 골반 본. 본 위치를 그대로 쓰면 몸이 돌 때 골반이 흔들려 원 경계가 움직였다.
	// 본이 없으면 액터 위치.
	const USkeletalMeshComponent* MeshComponent = GetMesh();
	FVector Center = GetActorLocation();
	if (MeshComponent && MeshComponent->GetBoneIndex(MinAimCircleBoneName) != INDEX_NONE)
	{
		Center.Z = MeshComponent->GetBoneLocation(MinAimCircleBoneName).Z;
	}

	// 반지름: 중심 깊이에서 카메라 오른쪽으로 MinAimDistance(cm)만큼 간 점이 화면에서 떨어진 길이. 해상도·줌이 바뀌어도 같은 크기다.
	const FVector CameraRight = FRotationMatrix(PlayerController->PlayerCameraManager->GetCameraRotation()).GetScaledAxis(EAxis::Y);
	FVector2D CenterScreen, EdgeScreen;
	if (!PlayerController->ProjectWorldLocationToScreen(Center, CenterScreen)
		|| !PlayerController->ProjectWorldLocationToScreen(Center + CameraRight * MinAimDistance, EdgeScreen))
	{
		return false;
	}
	const float PixelsPerCm = FVector2D::Distance(CenterScreen, EdgeScreen) / MinAimDistance;
	if (PixelsPerCm <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	// 화면 거리(px)를 cm로 되돌린다. 레이저의 근접 구역 판정도 이 값을 MinAimDistance와 비교한다.
	OutDistance = FVector2D::Distance(FVector2D(MouseX, MouseY), CenterScreen) / PixelsPerCm;
	return true;
}

bool AMetropiaCharacter::GetRangedAimWorldDirection(FVector& OutDirection) const
{
	OutDirection = FVector::ZeroVector;

	// 몸통 회전과 같은 점을 본다. 가까울 때 가슴 높이 조준점이 몸 뒤로 넘어가 상체가 엉뚱한 쪽으로 돌던 것을 막는다. ( KAN-944 )
	FVector TargetLocation = FVector::ZeroVector;
	const bool bHasTargetLocation = GetMouseAimFacingLocation(TargetLocation);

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

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	UCombatDeathEffectController* DeathController =
		PlayerController ? PlayerController->FindComponentByClass<UCombatDeathEffectController>() : nullptr;

	// 사망 연출 시퀀스에 사망 애니메이션이 있으면 래그돌 대신 그 모션으로 쓰러진다. ( KAN-978 )
	LifeStateComponent->SetMeshRagdollOnDeath(!(DeathController && DeathController->HasDeathAnimation()));

	LifeStateComponent->Die();
	if (LifeStateComponent->IsDead() && DeathController)
	{
		DeathController->StartDeathSlowdown();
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
	// ( 261109 : KAN-1194 ) 수류탄(UMetropiaGrenadeAbility)이 AssetTags로 이 태그를 단다. 맞아도 폭발 판정까지 간다.
	ExcludedFromCancel.AddTag(FMetropiaGameplayTags::Get().State_SkillCasting);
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

	// 프로파일 FOV와 조준 FOV 변화량을 따로 보간해 더한다. 조준 줌은 프로파일 블렌드 속도와 무관하게 정해진 속도로 바뀐다. ( 261027 : KAN-1086 )
	if (BlendedProfileFOV <= 0.f)
	{
		BlendedProfileFOV = FollowCamera->FieldOfView;
	}
	BlendedProfileFOV = FMath::FInterpTo(BlendedProfileFOV, TargetFOV, DeltaTime, CameraBlendSpeed);
	const float TargetAimFOVOffset = bIsRangedAiming ? RangedAimFOVOffset : 0.f;
	BlendedAimFOVOffset = RangedAimFOVInterpSpeed > 0.f
		? FMath::FInterpTo(BlendedAimFOVOffset, TargetAimFOVOffset, DeltaTime, RangedAimFOVInterpSpeed)
		: TargetAimFOVOffset;
	FollowCamera->SetFieldOfView(FMath::Clamp(BlendedProfileFOV + BlendedAimFOVOffset, 5.f, 170.f));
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
