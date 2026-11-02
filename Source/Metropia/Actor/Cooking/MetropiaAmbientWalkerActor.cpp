/*
* [261029] 걷기 애님 후보 배열(WalkAnimations)에서 켜질 때마다 하나를 골라 쓰도록 변경
* [261027] 개찰구 배경 손님용 가벼운 워커 액터 추가
* [261027] 블루프린트로 상속할 수 있게 열고, 켜질 때마다 호출되는 OnWalkerActivated 이벤트와 외곽선 컴포넌트 추가
*          외형(메시/머티리얼/옷 랜덤)은 매니저가 복사하지 않고 워커 BP가 정한다
* [261027] 손님 캐릭터와 같은 규칙으로 Crowd_Cap 모자를 hat_Socket에 붙이고 HatSpawnChance 확률로 켜질 때마다 보이거나 숨김
* [261027] 워커가 Detour Crowd 에이전트를 겸하도록 ACharacter로 바꾸고 SetNavDriven/PlaceAtFeet/SetWalkSpeed 추가
*          (별도 에이전트 폰과 AttachToAgent/DetachFromAgent는 없앰)
* [261027] 이전 구조의 BP가 저장해 둔 WalkerMesh 값이 빈 컴포넌트를 가리켜 애니메이션/모자/외곽선이 엉뚱한 메시에 적용되던 문제 수정
*          (애님·모자·외곽선은 GetMesh() 기준으로 동작하고 WalkerMesh는 PostInitializeComponents에서 GetMesh()로 되돌림)
* @date 2026-10-27
*/

#include "MetropiaAmbientWalkerActor.h"

#include "AIController.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/CrowdFollowingComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Metropia/AI/MetropiaAmbientAgentController.h"
#include "Metropia/Animation/MetropiaCookingCustomerAnimInstance.h"

namespace MetropiaAmbientWalker
{
	// 손님 캐릭터(AMetropiaCookingCustomerCharacter)의 기본 애님과 같은 에셋이다. BP 기본값이 비어 있을 때의 대체다.
	const TCHAR* IdlePath = TEXT("/Game/Assets/Characters/MyAlice/Animations/MyAlice_MM_Idle.MyAlice_MM_Idle");
	const TCHAR* MovePath = TEXT("/Game/Assets/Characters/MyAlice/Animations/MyAlice_MF_Unarmed_Walk_Fwd.MyAlice_MF_Unarmed_Walk_Fwd");

	// 손님 캐릭터와 비슷한 캡슐 크기. Crowd가 이 반지름으로 서로의 간격을 계산한다. BP에서 바꿀 수 있다.
	constexpr float CapsuleRadius = 34.f;
	constexpr float CapsuleHalfHeight = 88.f;
}

AMetropiaAmbientWalkerActor::AMetropiaAmbientWalkerActor()
{
	// 이동은 CharacterMovement가 틱하고 스플라인 모드는 매니저가 옮기므로 액터 틱은 필요 없다.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	AIControllerClass = AMetropiaAmbientAgentController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->InitCapsuleSize(MetropiaAmbientWalker::CapsuleRadius, MetropiaAmbientWalker::CapsuleHalfHeight);
	// 월드 지형만 막는다. 다른 폰과 커서 트레이스에는 반응하지 않는다.
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Capsule->SetCanEverAffectNavigation(false);

	WalkerMesh = GetMesh();
	WalkerMesh->SetRelativeLocationAndRotation(
		FVector(0.f, 0.f, -MetropiaAmbientWalker::CapsuleHalfHeight), FRotator(0.f, -90.f, 0.f));
	WalkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WalkerMesh->SetGenerateOverlapEvents(false);
	WalkerMesh->SetCanEverAffectNavigation(false);
	// 숨겨진(풀에 있는) 워커와 화면 밖 워커는 포즈를 갱신하지 않는다.
	WalkerMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	WalkerMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	WalkerMesh->SetAnimInstanceClass(UMetropiaCookingCustomerAnimInstance::StaticClass());

	WalkerOutline = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WalkerOutline"));
	WalkerOutline->SetupAttachment(WalkerMesh);
	WalkerOutline->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WalkerOutline->SetGenerateOverlapEvents(false);
	WalkerOutline->SetCanEverAffectNavigation(false);
	WalkerOutline->SetLeaderPoseComponent(WalkerMesh);
	WalkerOutline->bUseBoundsFromLeaderPoseComponent = true;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	// 이동 방향으로 몸을 돌린다.
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 360.f, 0.f);
	// Detour Crowd와 RVO는 함께 쓸 수 없다.
	Movement->bUseRVOAvoidance = false;

	// Crowd 모드가 아닐 때는 충돌이 없어 클릭/호버와 손님 스폰을 방해하지 않는다. BP에서 컴포넌트를 더해도 액터 전체 충돌이 꺼져 있다.
	SetActorEnableCollision(false);
	// 매니저가 켜기 전에는 보이지 않는다.
	SetActorHiddenInGame(true);

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> IdleFinder(MetropiaAmbientWalker::IdlePath);
	if (IdleFinder.Succeeded())
	{
		IdleAnimation = IdleFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> MoveFinder(MetropiaAmbientWalker::MovePath);
	if (MoveFinder.Succeeded())
	{
		MoveAnimation = MoveFinder.Object;
	}
}

void AMetropiaAmbientWalkerActor::PostInitializeComponents()
{
	RebindBodyMesh();
	Super::PostInitializeComponents();
}

void AMetropiaAmbientWalkerActor::RebindBodyMesh()
{
	// 부모를 AActor에서 ACharacter로 바꾸기 전에 저장된 BP는 이전 구조의 WalkerMesh 컴포넌트를 CDO에 그대로 가지고 있고,
	// 저장된 WalkerMesh 값이 그 빈 컴포넌트를 가리킨다. 그대로 두면 BP 그래프가 보는 WalkerMesh도 빈 컴포넌트가 되므로
	// 항상 실제 캐릭터 메시를 가리키게 되돌린다.
	WalkerMesh = GetMesh();
}

void AMetropiaAmbientWalkerActor::BeginPlay()
{
	Super::BeginPlay();

	USkeletalMeshComponent* BodyMesh = GetMesh();
	if (IsValid(BodyMesh) && IsValid(WalkerOutline))
	{
		// 손님 캐릭터와 같은 방식으로 외곽선 메시가 본 메시의 포즈를 따라가게 한다. BP에서 따로 지정한 메시는 유지한다.
		// BP에 저장된 따라갈 대상이 이전 구조의 흔적일 수 있어 항상 실제 캐릭터 메시로 다시 지정한다.
		if (!IsValid(WalkerOutline->GetSkeletalMeshAsset()))
		{
			WalkerOutline->SetSkeletalMesh(BodyMesh->GetSkeletalMeshAsset());
		}
		WalkerOutline->SetLeaderPoseComponent(BodyMesh, true);
	}

	// BP BeginPlay(Super::BeginPlay)가 끝난 뒤 모자를 찾아 소켓에 붙인다. 보임/숨김은 켜질 때마다 정한다.
	CollectHatComponents();
	AttachHatComponents();

	RefreshAnimation();

	// 매니저가 Crowd 모드로 켜기 전까지는 CharacterMovement가 바닥을 찾아 떨어지지 않게 멈춰 둔다.
	if (!bNavDriven)
	{
		SetNavDriven(false);
	}
}

void AMetropiaAmbientWalkerActor::Destroyed()
{
	// 캐릭터가 사라지면 AI 컨트롤러도 함께 정리한다.
	if (AController* OwningController = GetController())
	{
		OwningController->Destroy();
	}
	Super::Destroyed();
}

void AMetropiaAmbientWalkerActor::CollectHatComponents()
{
	HatComponents.Reset();

	TArray<USkeletalMeshComponent*> MeshComponents;
	GetComponents<USkeletalMeshComponent>(MeshComponents);
	for (USkeletalMeshComponent* MeshComponent : MeshComponents)
	{
		if (!IsValid(MeshComponent) || MeshComponent == GetMesh() || MeshComponent == WalkerOutline)
		{
			continue;
		}

		const USkeletalMesh* HatMesh = MeshComponent->GetSkeletalMeshAsset();
		if (!HatMesh || HatMesh->GetFName() != HatMeshName)
		{
			continue;
		}

		// 부모도 같은 메시인 컴포넌트는 모자의 외곽선이다. 부모를 따라가므로 따로 붙이지 않는다.
		const USkeletalMeshComponent* ParentMesh = Cast<USkeletalMeshComponent>(MeshComponent->GetAttachParent());
		if (ParentMesh && ParentMesh->GetSkeletalMeshAsset() == HatMesh)
		{
			continue;
		}

		HatComponents.Add(MeshComponent);
	}
}

void AMetropiaAmbientWalkerActor::AttachHatComponents()
{
	USkeletalMeshComponent* BodyMesh = GetMesh();
	if (HatComponents.IsEmpty() || !IsValid(BodyMesh))
	{
		return;
	}

	if (!BodyMesh->DoesSocketExist(HatSocketName))
	{
		UE_LOG(LogTemp, Warning, TEXT("MetropiaAmbientWalkerActor : hat attachment failed, socket %s not found. Actor=%s"),
			*HatSocketName.ToString(), *GetNameSafe(this));
		return;
	}

	for (USkeletalMeshComponent* HatComponent : HatComponents)
	{
		if (IsValid(HatComponent))
		{
			HatComponent->AttachToComponent(BodyMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HatSocketName);
		}
	}
}

void AMetropiaAmbientWalkerActor::RollHat()
{
	// 모자가 없으면 확률을 뽑지 않는다. FRand는 [0, 1)이므로 확률 0이면 항상 맨머리, 1이면 항상 착용한다.
	bWearingHat = !HatComponents.IsEmpty() && FMath::FRand() < FMath::Clamp(HatSpawnChance, 0.f, 1.f);
	for (USkeletalMeshComponent* HatComponent : HatComponents)
	{
		if (IsValid(HatComponent))
		{
			// 하위 컴포넌트(모자 외곽선)도 함께 보이거나 숨긴다.
			HatComponent->SetVisibility(bWearingHat, true);
		}
	}
}

void AMetropiaAmbientWalkerActor::SetActive(bool bInActive)
{
	bActive = bInActive;
	SetActorHiddenInGame(!bInActive);

	if (!bInActive)
	{
		// 풀에 돌려보내면 Crowd 이동과 충돌도 함께 끈다.
		if (bNavDriven)
		{
			SetNavDriven(false);
		}
		return;
	}

	++ActivationCount;
	// 걷기 애님은 켜질 때 한 번만 고른다. 걷는 동안 RefreshAnimation이 다시 불려도 같은 애님이 유지된다.
	PickWalkAnimation();
	// BP가 메시나 애님을 바꿨을 수 있으므로 다시 전달하고, 모자를 뽑은 뒤 BP 이벤트를 호출한다.
	RefreshAnimation();
	RollHat();
	OnWalkerActivated();
}

void AMetropiaAmbientWalkerActor::PlaceAtFeet(const FVector& FootLocation, const FRotator& Rotation)
{
	SetActorLocationAndRotation(FootLocation + FVector(0.f, 0.f, GetFootOffsetZ()), Rotation,
		false, nullptr, ETeleportType::TeleportPhysics);
}

float AMetropiaAmbientWalkerActor::GetFootOffsetZ() const
{
	return GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
}

void AMetropiaAmbientWalkerActor::SetWalkSpeed(float Speed)
{
	GetCharacterMovement()->MaxWalkSpeed = FMath::Max(Speed, 1.f);
}

void AMetropiaAmbientWalkerActor::SetNavDriven(bool bInNavDriven)
{
	bNavDriven = bInNavDriven;
	UCharacterMovementComponent* Movement = GetCharacterMovement();

	if (bInNavDriven)
	{
		// 지형 충돌을 켜고 CharacterMovement를 걷기로 되돌려 바닥을 따라 걷게 한다.
		SetActorEnableCollision(true);
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Walking);
		SetCrowdSimulationEnabled(true);
		return;
	}

	if (AController* OwningController = GetController())
	{
		OwningController->StopMovement();
	}
	Movement->StopMovementImmediately();
	// 스플라인 모드와 풀에서는 매니저가 위치를 정하므로 CharacterMovement가 개입하지 않게 한다.
	Movement->DisableMovement();
	SetActorEnableCollision(false);

	// 이동 완료 알림 안에서 불릴 수 있다. Crowd 매니저가 에이전트를 순회하는 동안 상태를 바꾸지 않도록 다음 틱에 끈다.
	// 그 사이 다시 켜졌다면 그대로 둔다.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!bNavDriven)
			{
				SetCrowdSimulationEnabled(false);
			}
		}));
	}
}

void AMetropiaAmbientWalkerActor::SetCrowdSimulationEnabled(bool bEnabled)
{
	const AAIController* AIController = Cast<AAIController>(GetController());
	if (UCrowdFollowingComponent* CrowdComponent = IsValid(AIController)
		? Cast<UCrowdFollowingComponent>(AIController->GetPathFollowingComponent()) : nullptr)
	{
		// Disabled는 다른 에이전트가 이 워커를 피하지도 않는 상태라 풀에 쉬는 워커가 통로를 막지 않는다.
		CrowdComponent->SetCrowdSimulationState(bEnabled ? ECrowdSimulationState::Enabled : ECrowdSimulationState::Disabled);
	}
}

void AMetropiaAmbientWalkerActor::RefreshAnimation()
{
	USkeletalMeshComponent* BodyMesh = GetMesh();
	if (!IsValid(BodyMesh))
	{
		return;
	}

	// 상태는 애님 인스턴스가 보관하므로 한 번 전달하면 계속 걷는다. 메시가 바뀌어 인스턴스가 재생성되면 다시 호출한다.
	if (auto* AnimInstance = Cast<UMetropiaCookingCustomerAnimInstance>(BodyMesh->GetAnimInstance()))
	{
		AnimInstance->SetAnimationState(IdleAnimation, GetActiveMoveAnimation(), nullptr, true, false, 0.f, 0.f, 0.f);
	}
}

void AMetropiaAmbientWalkerActor::PickWalkAnimation()
{
	TArray<UAnimSequenceBase*> Candidates;
	for (UAnimSequenceBase* Candidate : WalkAnimations)
	{
		if (IsValid(Candidate))
		{
			Candidates.Add(Candidate);
		}
	}

	ActiveWalkAnimation = Candidates.IsEmpty() ? nullptr : Candidates[FMath::RandHelper(Candidates.Num())];
}

UAnimSequenceBase* AMetropiaAmbientWalkerActor::GetActiveMoveAnimation() const
{
	return IsValid(ActiveWalkAnimation) ? ActiveWalkAnimation.Get() : MoveAnimation.Get();
}
