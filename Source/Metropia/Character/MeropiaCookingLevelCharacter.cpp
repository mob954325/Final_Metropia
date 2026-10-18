#include "MeropiaCookingLevelCharacter.h"
#include "Metropia/Components/Cooking/MetropiaCookingCoinAbsorberComponent.h"

#include "Components/WidgetComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "EngineUtils.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Cooking/MetropiaTrashCanActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Components/GAS/MetropiaAbilitySetupComponent.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Components/Character/MetropiaFootstepDustComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Cooking/MetropiaCookingPlayerHeldWidget.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"

AMeropiaCookingLevelCharacter::AMeropiaCookingLevelCharacter()
{
	CoinAbsorberComponent = CreateDefaultSubobject<UMetropiaCookingCoinAbsorberComponent>(TEXT("CoinAbsorberComponent"));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = InteractionFocusUpdateInterval; // 현재는 상호작용 확인용으로만 쓰임 (260921 : 이성호)

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->bOrientRotationToMovement = true;

		// 장사 맵에서는 가속 없이 처음부터 이동 속도(MaxWalkSpeed)로 걷고, 손을 떼면 바로 멈춘다. ( 261002 )
		// 기본값(가속 2048)이면 출발할 때 점점 빨라져서 걷는 속도가 들쭉날쭉해 보였다.
		MovementComponent->MaxAcceleration = 100000.f;
		MovementComponent->BrakingDecelerationWalking = 100000.f;
		MovementComponent->bRequestedMoveUseAcceleration = false;
	}

	CharacterOutline = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Character_Outline"));
	CharacterOutline->SetupAttachment(GetMesh());
	CharacterOutline->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CharacterOutline->SetGenerateOverlapEvents(false);
	CharacterOutline->SetLeaderPoseComponent(GetMesh());
	CharacterOutline->bUseBoundsFromLeaderPoseComponent = true;

	AbilitySystemComponent = CreateDefaultSubobject<UMetropiaAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);

	AbilitySetupComponent = CreateDefaultSubobject<UMetropiaAbilitySetupComponent>("AbilitySetupComponent");
	RoutingRangeComponent = CreateDefaultSubobject<UMetropiaRoutingRangeComponent>("RoutingRangeComponent");
	HeldItemComponent = CreateDefaultSubobject<UMeropiaCookingHeldItemComponent>("HeldItemComponent");
	FootstepDustComponent = CreateDefaultSubobject<UMetropiaFootstepDustComponent>("FootstepDustComponent");

	// 들고 있는 아이템을 보여주는 아이콘. AMetropiaCookingCustomerCharacter의
	// OrderViewerWidget과 같은 방식으로 메시에 붙인다.
	HeldItemIconWidget = CreateDefaultSubobject<UWidgetComponent>("HeldItemIconWidget");
	HeldItemIconWidget->SetupAttachment(GetMesh());
	HeldItemIconWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

UAbilitySystemComponent* AMeropiaCookingLevelCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMeropiaCookingLevelCharacter::SetMovementLocked(const bool bLocked)
{
	bMovementLocked = bLocked;
	if (bLocked)
	{
		if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
		{
			MovementComponent->StopMovementImmediately();
		}
	}
}

USkeletalMeshComponent* AMeropiaCookingLevelCharacter::GetCharacterOutlineMeshComponent() const
{
	return CharacterOutline;
}

void AMeropiaCookingLevelCharacter::PostInitProperties()
{
	Super::PostInitProperties();

	if (bEnableOccludedSilhouette)
	{
		GetMesh()->SetRenderCustomDepth(true);
		GetMesh()->SetCustomDepthStencilValue(OccludedSilhouetteStencilValue);

		// 아웃라인 메시의 깊이 판정이 본체 메시와 맞도록 같은 스텐실 값을 설정한다.
		CharacterOutline->SetRenderCustomDepth(true);
		CharacterOutline->SetCustomDepthStencilValue(OccludedSilhouetteStencilValue);
	}
}

void AMeropiaCookingLevelCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (CharacterOutline)
	{
		CharacterOutline->SetSkeletalMesh(GetMesh()->GetSkeletalMeshAsset());
		CharacterOutline->SetLeaderPoseComponent(GetMesh(), true);
	}

	if (IsValid(AbilitySetupComponent) && IsValid(AbilitySystemComponent))
	{
		AbilitySetupComponent->InitializeCharacterAbilities(AbilitySystemComponent, this, this);
	}

	if (IsValid(HeldItemIconWidget))
	{
		HeldItemIconWidget->SetVisibility(false);
	}

	if (IsValid(HeldItemComponent))
	{
		HeldItemComponent->OnHeldItemChangedNative.AddDynamic(this, &AMeropiaCookingLevelCharacter::RefreshHeldItemIcon);

		// 이미 뭔가 들고 스폰되는 경우(리스폰 등)를 대비해 현재 상태로 한 번 맞춰둔다.
		RefreshHeldItemIcon();
	}
}

void AMeropiaCookingLevelCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	RefreshFocusedInteractable();
}

void AMeropiaCookingLevelCharacter::RefreshHeldItemIcon()
{	
	if (!IsValid(HeldItemIconWidget))
	{
		return;
	}

	if (!HeldItemComponent)
	{
		return;
	}
	
	UUserWidget* UserWidget = HeldItemIconWidget->GetUserWidgetObject();
	if (!UserWidget)
	{
		HeldItemIconWidget->InitWidget();
		UserWidget = HeldItemIconWidget->GetUserWidgetObject();
	}

	UMetropiaCookingPlayerHeldWidget* IconWidget = Cast<UMetropiaCookingPlayerHeldWidget>(UserWidget);
	if (!IconWidget)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingLevelCharacter::RefreshHeldItemIcon could not resolve a UMetropiaCookingPlayerHeldWidget. "
				"Set HeldItemIconWidget's WidgetClass to a UMetropiaCookingPlayerHeldWidget based WBP. Actor=%s"),
			*GetNameSafe(this));
		HeldItemIconWidget->SetVisibility(false);
		return;
	}
	
	IconWidget->ClearAllIcons();
	const TArray<AMeropiaCookingItemActor*> items = HeldItemComponent->GetHeldAllItem();
	if (items.IsEmpty())
	{
		HeldItemIconWidget->SetVisibility(false);
		return;
	}
	
	for (int itemIndex = 0; itemIndex < 3; itemIndex++)
	{
		// 아이템 없으면 비우기
		if (itemIndex >= items.Num())
		{
			IconWidget->ClearIcon(itemIndex);
			continue;
		}
		
		// 있으면 아이템 아이콘 등록
		const AMetropiaItemActor* HeldItem = Cast<AMetropiaItemActor>(items[itemIndex]);
		if (!IsValid(HeldItem) || !IsValid(HeldItem->GetItemComponent()))
		{
			continue;
		}

		// 이미지 프래그먼트 가져오기
		const FInv_ItemManifest Manifest = HeldItem->GetItemComponent()->GetItemManifest();
		const FInv_ImageFragment* ImageFragment = UMetropiaBlueprintFunctionLibrary::FindIconFragmentOrNull(Manifest);
		if (!ImageFragment)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("AMeropiaCookingLevelCharacter::RefreshHeldItemIcon found no icon fragment. Item=%s"),
				*GetNameSafe(HeldItem));
			continue;
		}
		
		IconWidget->SetIcon(ImageFragment->GetIcon(), itemIndex);
	}
	
	HeldItemIconWidget->SetVisibility(true);
}

void AMeropiaCookingLevelCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

AMetropiaTrashCanActor* AMeropiaCookingLevelCharacter::ResolveTrashCanActor() const
{
	if (IsValid(TrashCanActor))
	{
		return TrashCanActor;
	}

	const UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return nullptr;
	}

	AMetropiaTrashCanActor* ClosestTrashCan = nullptr;
	float ClosestDistanceSquared = TNumericLimits<float>::Max();
	for (TActorIterator<AMetropiaTrashCanActor> It(World); It; ++It)
	{
		const float DistanceSquared = FVector::DistSquared(GetActorLocation(), It->GetActorLocation());
		if (DistanceSquared < ClosestDistanceSquared)
		{
			ClosestDistanceSquared = DistanceSquared;
			ClosestTrashCan = *It;
		}
	}

	return ClosestTrashCan;
}

bool AMeropiaCookingLevelCharacter::TryDiscardHeldItemToTrashCan()
{
	if (!HasAuthority() || !IsValid(HeldItemComponent))
	{
		return false;
	}

	AMetropiaTrashCanActor* TrashCan = ResolveTrashCanActor();
	if (!IsValid(TrashCan))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingLevelCharacter::TryDiscardHeldItemToTrashCan found no AMetropiaTrashCanActor. "
				"Place one in the level or set TrashCanActor. Actor=%s"),
			*GetNameSafe(this));
		return false;
	}

	return HeldItemComponent->TryDropToTrashCan(TrashCan);
}

AActor* AMeropiaCookingLevelCharacter::FindClosestWorldInteractable() const
{
	const UWorld* World = GetWorld();
	if (!IsValid(World) || !IsValid(RoutingRangeComponent))
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;

	FCollisionQueryParams QueryParams(
		SCENE_QUERY_STAT(CookingInteractionFocus),
		false,
		this);

	World->OverlapMultiByChannel(
		Overlaps,
		GetActorLocation(),
		FQuat::Identity,
		ECC_ItemTrace,
		FCollisionShape::MakeSphere(
			RoutingRangeComponent->GetRoutingRange()),
		QueryParams);
	
	const bool bHasOverlap = !Overlaps.IsEmpty();	
	if (!bHasOverlap)
	{
		return nullptr;
	}

	AActor* ClosestActor = nullptr;
	float ClosestDistanceSquared = TNumericLimits<float>::Max();

	// 액터에 여러 충돌 컴포넌트가 있으면 중복으로 들어올 수 있다.
	TSet<AActor*> CheckedActors;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();

		if (!IsValid(Candidate) ||
			Candidate == this ||
			CheckedActors.Contains(Candidate) ||
			!Candidate->Implements<UMetropiaWorldInteractableInterface>())
		{
			continue;
		}

		CheckedActors.Add(Candidate);

		const float DistanceSquared = FVector::DistSquared2D(
			GetActorLocation(),
			Candidate->GetActorLocation());

		if (DistanceSquared < ClosestDistanceSquared
			|| (DistanceSquared == ClosestDistanceSquared && ClosestActor
				&& Candidate->GetUniqueID() < ClosestActor->GetUniqueID()))
		{
			ClosestDistanceSquared = DistanceSquared;
			ClosestActor = Candidate;
		}
	}

	return ClosestActor;
}

void AMeropiaCookingLevelCharacter::RefreshFocusedInteractable()
{
	// Overlay는 로컬 플레이어에게만 필요한 시각 효과다.
	if (!IsLocallyControlled())
	{
		return;
	}

	SetFocusedInteractable(FindClosestWorldInteractable());
}

void AMeropiaCookingLevelCharacter::SetFocusedInteractable(AActor* NewTarget)
{
	AActor* PreviousTarget = FocusedInteractable.Get();

	if (PreviousTarget == NewTarget)
	{
		return;
	}

	if (IsValid(PreviousTarget) &&
		PreviousTarget->Implements<UMetropiaWorldInteractableInterface>())
	{
		IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(
			PreviousTarget,
			this,
			false);
	}

	FocusedInteractable = NewTarget;

	if (IsValid(NewTarget) &&
		NewTarget->Implements<UMetropiaWorldInteractableInterface>())
	{
		IMetropiaWorldInteractableInterface::Execute_SetInteractionFocused(
			NewTarget,
			this,
			true);
	}
}
