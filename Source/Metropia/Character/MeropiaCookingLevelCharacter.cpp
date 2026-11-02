/*
* [261028] 아이템 GameplayTag와 공통 DataAsset으로 주문·소지 슬롯 배경색 통일
* @date 2026-10-28
*/

/*
* [261027] 영업 전환 시 포커스를 갱신하고 영업 외 재료 상자 안내를 차단
* @date 2026-10-27
*/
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
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Cooking/MetropiaTrashCanActor.h"
#include "Metropia/Actor/Cooking/MetropiaItemSpawner.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Components/GAS/MetropiaAbilitySetupComponent.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Components/Character/MetropiaFootstepDustComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Cooking/MetropiaCookingHeldSlotsWidget.h"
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
	HeldSlotsWidgetClass = UMetropiaCookingHeldSlotsWidget::StaticClass();
}

UAbilitySystemComponent* AMeropiaCookingLevelCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMeropiaCookingLevelCharacter::SetHeldPanelHiddenForChopping(const bool bHide)
{
	if (bHeldPanelHiddenForChopping == bHide)
	{
		return;
	}
	bHeldPanelHiddenForChopping = bHide;
	RefreshHeldItemIcon();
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

		// [261021] 재료 소지 패널로 교체. 패널 아래쪽이 머리 위 기준점에 오도록 피벗을 아래 가운데로 둔다.
		if (HeldSlotsWidgetClass)
		{
			HeldItemIconWidget->SetWidgetClass(HeldSlotsWidgetClass);
			HeldItemIconWidget->SetPivot(FVector2D(0.5f, 1.f));
			HeldItemIconWidget->SetDrawAtDesiredSize(false);
			HeldItemIconWidget->InitWidget();
			if (UMetropiaCookingHeldSlotsWidget* SlotsWidget = Cast<UMetropiaCookingHeldSlotsWidget>(HeldItemIconWidget->GetUserWidgetObject()))
			{
				SlotsWidget->SetItemBackgroundColors(ItemBackgroundColors);
				const FVector2D PanelSize = SlotsWidget->GetPanelSize();
				HeldItemIconWidget->SetDrawSize(FVector2D(FMath::CeilToFloat(PanelSize.X), FMath::CeilToFloat(PanelSize.Y)));
			}
		}
	}

	BindCustomerSpawner();

	if (IsValid(HeldItemComponent))
	{
		HeldItemComponent->OnHeldItemChangedNative.AddDynamic(this, &AMeropiaCookingLevelCharacter::RefreshHeldItemIcon);

		// 이미 뭔가 들고 스폰되는 경우(리스폰 등)를 대비해 현재 상태로 한 번 맞춰둔다.
		RefreshHeldItemIcon();
	}
}

void AMeropiaCookingLevelCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get())
	{
		CustomerSpawner->OnCustomerSpawnStartSignature.RemoveDynamic(this, &ThisClass::HandleCustomerSpawnStart);
		CustomerSpawner->OnCustomerSpawnEndSignature.RemoveDynamic(this, &ThisClass::HandleCustomerSpawnEnd);
	}
	CachedCustomerSpawner.Reset();

	Super::EndPlay(EndPlayReason);
}

void AMeropiaCookingLevelCharacter::BindCustomerSpawner()
{
	if (CachedCustomerSpawner.IsValid())
	{
		return;
	}

	AMetropiaCookingCustomerSpawner* CustomerSpawner = Cast<AMetropiaCookingCustomerSpawner>(
		UGameplayStatics::GetActorOfClass(this, AMetropiaCookingCustomerSpawner::StaticClass()));
	if (!IsValid(CustomerSpawner))
	{
		return;
	}

	CachedCustomerSpawner = CustomerSpawner;
	CustomerSpawner->OnCustomerSpawnStartSignature.AddUniqueDynamic(this, &ThisClass::HandleCustomerSpawnStart);
	CustomerSpawner->OnCustomerSpawnEndSignature.AddUniqueDynamic(this, &ThisClass::HandleCustomerSpawnEnd);
}

bool AMeropiaCookingLevelCharacter::IsHeldItemIconAllowed()
{
	BindCustomerSpawner();

	const AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get();
	// 손님 스포너가 없는 레벨(테스트 등)에서는 영업 상태를 알 수 없으므로 항상 보여 준다.
	return !IsValid(CustomerSpawner) || CustomerSpawner->IsRoundActive();
}

void AMeropiaCookingLevelCharacter::HandleCustomerSpawnStart(const float Duration)
{
	RefreshHeldItemIcon();
	SetFocusedInteractable(nullptr);
	RefreshFocusedInteractable();
}

void AMeropiaCookingLevelCharacter::HandleCustomerSpawnEnd()
{
	RefreshHeldItemIcon();
	SetFocusedInteractable(nullptr);
	RefreshFocusedInteractable();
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
	
	// [261026] 장사 전·후에는 패널을 끈다(KAN-1048).
	// [261028] 도마에서 칼질하는 동안(연타 안내가 떠 있는 동안)에도 끈다(KAN-1093).
	if (!IsHeldItemIconAllowed() || bHeldPanelHiddenForChopping)
	{
		HeldItemIconWidget->SetVisibility(false);
		return;
	}

	UUserWidget* UserWidget = HeldItemIconWidget->GetUserWidgetObject();
	if (!UserWidget)
	{
		HeldItemIconWidget->InitWidget();
		UserWidget = HeldItemIconWidget->GetUserWidgetObject();
	}

	// [261021] 재료 소지 패널: 빈손이어도 패널(칸 1 회전)을 보여 준다. 칸 배정과 연출은 패널이 한다.
	if (UMetropiaCookingHeldSlotsWidget* SlotsWidget = Cast<UMetropiaCookingHeldSlotsWidget>(UserWidget))
	{
		TArray<FMetropiaHeldSlotItem> SlotItems;
		for (AMeropiaCookingItemActor* Item : HeldItemComponent->GetHeldAllItem())
		{
			const AMetropiaItemActor* HeldItem = Cast<AMetropiaItemActor>(Item);
			if (!IsValid(HeldItem) || !IsValid(HeldItem->GetItemComponent()))
			{
				continue;
			}
			const FInv_ItemManifest Manifest = HeldItem->GetItemComponent()->GetItemManifest();
			const FInv_ImageFragment* ImageFragment = UMetropiaBlueprintFunctionLibrary::FindIconFragmentOrNull(Manifest);
			FMetropiaHeldSlotItem& SlotItem = SlotItems.AddDefaulted_GetRef();
			SlotItem.Key = HeldItem;
			SlotItem.ItemType = Manifest.GetItemType();
			SlotItem.Icon = ImageFragment ? ImageFragment->GetIcon() : nullptr;
		}
		SlotsWidget->SetItemBackgroundColors(ItemBackgroundColors);
		SlotsWidget->SetHeldItems(SlotItems);
		HeldItemIconWidget->SetVisibility(true);
		return;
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

		// 종료 후 같은 상자를 계속 바라봐도 안내가 다시 켜지지 않게 후보에서 제외한다.
		const AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get();
		if (Candidate->IsA<AMetropiaItemSpawner>() && IsValid(CustomerSpawner)
			&& !CustomerSpawner->IsRoundActive())
		{
			continue;
		}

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
