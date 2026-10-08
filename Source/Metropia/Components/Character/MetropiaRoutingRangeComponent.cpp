/*
* [261002] 로컬 플레이어가 선택한 상호작용 대상의 아이콘만 활성화
* [261002] 실제 선택 대상의 행동 위젯 생성과 표시 연결
* [261002] PC의 공유 컨트롤러에 표시 대상을 전달하도록 변경
* @date 2026-10-02
*/

#include "MetropiaRoutingRangeComponent.h"

#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionIconComponent.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionWidgetController.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"

UMetropiaRoutingRangeComponent::UMetropiaRoutingRangeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UMetropiaRoutingRangeComponent::TickComponent(
	float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const APawn* PlayerPawn = Cast<APawn>(GetOwner());
	AActor* Target = IsValid(PlayerPawn) && PlayerPawn->IsPlayerControlled() && PlayerPawn->IsLocallyControlled()
		? FindWorldInteractionTarget() : nullptr;
	SetFocusedInteractionIcon(IsValid(Target)
		? Target->FindComponentByClass<UMetropiaInteractionIconComponent>() : nullptr);
	RefreshInteractionWidget(Target);
}

void UMetropiaRoutingRangeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetFocusedInteractionIcon(nullptr);
	ClearInteractionWidget();
	Super::EndPlay(EndPlayReason);
}

AActor* UMetropiaRoutingRangeComponent::FindWorldInteractionTarget() const
{
	const AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (!IsValid(Owner) || !IsValid(World) || RoutingRange <= 0.f)
	{
		return nullptr;
	}

	if (const AMeropiaCookingLevelCharacter* CookingCharacter = Cast<AMeropiaCookingLevelCharacter>(Owner))
	{
		// 요리의 거리 판정과 동률 처리 규칙은 기존 선택 경로를 그대로 사용한다.
		return CookingCharacter->FindClosestWorldInteractable();
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WorldInteractionTarget), false, Owner);
	World->OverlapMultiByChannel(Overlaps, Owner->GetActorLocation(), FQuat::Identity,
		ECC_ItemTrace, FCollisionShape::MakeSphere(RoutingRange), QueryParams);

	AActor* ClosestActor = nullptr;
	float ClosestDistanceSquared = TNumericLimits<float>::Max();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!IsValid(Candidate) || Candidate == Owner ||
			!Candidate->Implements<UMetropiaWorldInteractableInterface>())
		{
			continue;
		}

		const UMetropiaInteractionIconComponent* Icon =
			Candidate->FindComponentByClass<UMetropiaInteractionIconComponent>();
		if (IsValid(Icon) && !Icon->IsInteractionAvailable())
		{
			continue;
		}

		const float DistanceSquared = FVector::DistSquared(Owner->GetActorLocation(), Candidate->GetActorLocation());
		if (DistanceSquared < ClosestDistanceSquared ||
			(DistanceSquared == ClosestDistanceSquared && ClosestActor && Candidate->GetUniqueID() < ClosestActor->GetUniqueID()))
		{
			ClosestDistanceSquared = DistanceSquared;
			ClosestActor = Candidate;
		}
	}

	return ClosestActor;
}

void UMetropiaRoutingRangeComponent::SetFocusedInteractionIcon(UMetropiaInteractionIconComponent* NewIcon)
{
	UMetropiaInteractionIconComponent* PreviousIcon = FocusedInteractionIcon.Get();
	if (PreviousIcon == NewIcon)
	{
		return;
	}

	if (IsValid(PreviousIcon))
	{
		PreviousIcon->SetInteractionFocused(false);
	}

	FocusedInteractionIcon = NewIcon;
	if (IsValid(NewIcon))
	{
		NewIcon->SetInteractionFocused(true);
	}
}

void UMetropiaRoutingRangeComponent::RefreshInteractionWidget(AActor* TargetActor)
{
	if (!IsValid(TargetActor))
	{
		ClearInteractionWidget();
		return;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	APlayerController* PlayerController = IsValid(OwnerPawn)
		? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	UMetropiaInteractionWidgetController* Controller = FocusedInteractionWidgetController.Get();
	if (IsValid(Controller) && Controller->GetOwner() == PlayerController)
	{
		Controller->ShowInteraction(TargetActor);
		return;
	}

	ClearInteractionWidget();
	Controller = UMetropiaInteractionWidgetController::FindOrCreateForPlayer(PlayerController);
	if (IsValid(Controller))
	{
		FocusedInteractionWidgetController = Controller;
		Controller->ShowInteraction(TargetActor);
	}
}

void UMetropiaRoutingRangeComponent::ClearInteractionWidget()
{
	if (UMetropiaInteractionWidgetController* Controller = FocusedInteractionWidgetController.Get())
	{
		Controller->HideInteraction();
	}
	FocusedInteractionWidgetController.Reset();
}

void UMetropiaRoutingRangeComponent::OnRegister()
{
	Super::OnRegister();

	RefreshRangeDecal();
}

void UMetropiaRoutingRangeComponent::OnUnregister()
{
	SetFocusedInteractionIcon(nullptr);
	ClearInteractionWidget();

	if (IsValid(RangeDecalComponent))
	{
		RangeDecalComponent->DestroyComponent();
		RangeDecalComponent = nullptr;
	}

	Super::OnUnregister();
}

#if WITH_EDITOR
void UMetropiaRoutingRangeComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	RoutingRange = FMath::Max(0.f, RoutingRange);
	DecalProjectionDepth = FMath::Max(1.f, DecalProjectionDepth);
	RefreshRangeDecal();
}
#endif

void UMetropiaRoutingRangeComponent::SetRoutingRange(float InRoutingRange)
{
	RoutingRange = FMath::Max(0.f, InRoutingRange);
	RefreshRangeDecal();
	if (RoutingRange <= 0.f)
	{
		SetFocusedInteractionIcon(nullptr);
		ClearInteractionWidget();
	}
}

bool UMetropiaRoutingRangeComponent::IsActorInRoutingRange(const AActor* TargetActor) const
{
	if (!IsValid(TargetActor) || !IsValid(GetOwner()))
	{
		return false;
	}

	FVector BoundsOrigin = TargetActor->GetActorLocation();
	FVector BoundsExtent = FVector::ZeroVector;
	TargetActor->GetActorBounds(false, BoundsOrigin, BoundsExtent);

	const FVector OwnerLocation = GetOwner()->GetActorLocation();
	const FVector ClosestTargetLocation(
		FMath::Clamp(OwnerLocation.X, BoundsOrigin.X - BoundsExtent.X, BoundsOrigin.X + BoundsExtent.X),
		FMath::Clamp(OwnerLocation.Y, BoundsOrigin.Y - BoundsExtent.Y, BoundsOrigin.Y + BoundsExtent.Y),
		OwnerLocation.Z);

	return IsLocationInRoutingRange(ClosestTargetLocation);
}

bool UMetropiaRoutingRangeComponent::IsLocationInRoutingRange(const FVector& TargetLocation) const
{
	const AActor* Owner = GetOwner();
	if (!IsValid(Owner) || RoutingRange <= 0.f)
	{
		return false;
	}

	return FVector::DistSquared2D(Owner->GetActorLocation(), TargetLocation) <= FMath::Square(RoutingRange);
}

bool UMetropiaRoutingRangeComponent::ShouldShowRangeDecal(bool bInShowRangeDecal, bool bHasMaterial, float InRoutingRange)
{
	return bInShowRangeDecal && bHasMaterial && InRoutingRange > 0.f;
}

void UMetropiaRoutingRangeComponent::RefreshRangeDecal()
{
	const bool bVisible = ShouldShowRangeDecal(bShowRangeDecal, IsValid(RangeDecalMaterial), RoutingRange);

	// 보이지 않을 데칼은 만들지 않는다. 이미 만들어져 있다면 아래에서 숨김 처리까지 해야 하므로 반환하지 않는다.
	if (!bVisible && !IsValid(RangeDecalComponent))
	{
		return;
	}

	CreateRangeDecal();
	if (!IsValid(RangeDecalComponent))
	{
		return;
	}

	RangeDecalComponent->SetHiddenInGame(!bVisible);
	RangeDecalComponent->SetVisibility(bVisible, true);
	RangeDecalComponent->SetDecalMaterial(RangeDecalMaterial);
	RangeDecalComponent->DecalSize = FVector(DecalProjectionDepth, RoutingRange * 2.f, RoutingRange * 2.f);
	RangeDecalComponent->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	RangeDecalComponent->SetRelativeLocation(GetDecalRelativeLocation());
}

void UMetropiaRoutingRangeComponent::CreateRangeDecal()
{
	if (IsValid(RangeDecalComponent))
	{
		return;
	}

	AActor* Owner = GetOwner();
	USceneComponent* RootComponent = IsValid(Owner) ? Owner->GetRootComponent() : nullptr;
	if (!IsValid(RootComponent))
	{
		return;
	}

	RangeDecalComponent = NewObject<UDecalComponent>(Owner, TEXT("RoutingRangeDecal"));
	RangeDecalComponent->SetupAttachment(RootComponent);
	RangeDecalComponent->RegisterComponent();
}

FVector UMetropiaRoutingRangeComponent::GetDecalRelativeLocation() const
{
	float RelativeZ = DecalHeightOffset;
	const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* CapsuleComponent = IsValid(OwnerCharacter) ? OwnerCharacter->GetCapsuleComponent() : nullptr;
	if (IsValid(CapsuleComponent))
	{
		RelativeZ = -CapsuleComponent->GetScaledCapsuleHalfHeight() + DecalHeightOffset;
	}

	return FVector(0.f, 0.f, RelativeZ);
}
