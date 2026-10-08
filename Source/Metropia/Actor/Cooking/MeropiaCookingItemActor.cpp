#include "MeropiaCookingItemActor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "ItemSubsystem/Inv_ItemSubsystemTypes.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Net/UnrealNetwork.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"

AMeropiaCookingItemActor::AMeropiaCookingItemActor()
{
	// 팝인 연출 중에만 틱을 켠다. 부모 AMetropiaItemActor가 bCanEverTick = true로 두지만
	// 이 클래스는 평소 틱이 필요 없으므로 시작은 꺼둔다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(true);

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>("ItemMesh");
	SetRootComponent(ItemMesh);
	ItemMesh->SetIsReplicated(true);
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ItemMesh->SetCollisionResponseToAllChannels(ECR_Block);
	ItemMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	ItemMesh->SetCollisionResponseToChannel(ECC_ItemTrace, ECR_Block);
	ItemMesh->SetGenerateOverlapEvents(true);
	ItemMesh->SetEnableGravity(true);
	ItemMesh->SetSimulatePhysics(true);
}

void AMeropiaCookingItemActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMeropiaCookingItemActor, bPhysicsEnabled);
}

void AMeropiaCookingItemActor::BeginPlay()
{
	Super::BeginPlay();

	if (bPreparingForInventory)
	{
		// 생성 스크립트가 메시 설정을 바꿔도 보유용 생성 상태를 유지한다.
		SetActorEnableCollision(false);
		SetPhysicsEnabled(false, false);
	}

	if (HasAuthority())
	{
		RefreshSalePrice();
	}

	if (IsValid(ItemMesh))
	{
		// 픽업(AttachToHand의 SnapToTargetIncludingScale)이나 배치(TryPutDown의
		// SetActorTransform)가 스케일을 덮어쓰기 전, BP에서 설정한 원본 크기를 저장해둔다.
		OriginalItemScale = ItemMesh->GetRelativeScale3D();		
		ItemMesh->OnComponentBeginOverlap.AddDynamic(this, &AMeropiaCookingItemActor::OnDetectReceiver);
	}
}

void AMeropiaCookingItemActor::RefreshSalePrice()
{
	if (!HasAuthority())
	{
		return;
	}

	SalePrice = 0;
	
	UInv_ItemComponent* OwnedItemComponent = GetItemComponent();
	if (!IsValid(OwnedItemComponent))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingItemActor::RefreshSalePrice ItemComponent is invalid. Actor=%s"),
			*GetNameSafe(this));
		return;
	}

	const FInv_ItemManifest Manifest = OwnedItemComponent->GetItemManifest();
	const FInv_ItemBridgeFragment* BridgeFragment = Manifest.GetFragmentOfType<FInv_ItemBridgeFragment>();
	if (!BridgeFragment || BridgeFragment->GetExternalItemId().IsNone())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingItemActor::RefreshSalePrice BridgeFragment or ExternalItemId is invalid. Actor=%s"),
			*GetNameSafe(this));
		return;
	}

	UWorld* World = GetWorld();
	AMeropiaCookingGameMode* GameMode =
		IsValid(World) ? Cast<AMeropiaCookingGameMode>(World->GetAuthGameMode()) : nullptr;
	if (!IsValid(GameMode))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingItemActor::RefreshSalePrice CookingGameMode is unavailable. Actor=%s ItemId=%s"),
			*GetNameSafe(this),
			*BridgeFragment->GetExternalItemId().ToString());
		return;
	}

	SalePrice = GameMode->FindItemPrice(BridgeFragment->GetExternalItemId());
}

/**
 * @brief 콜리전과 물리를 비활성화합니다.
 */
void AMeropiaCookingItemActor::PrepareForInventory()
{
	bPreparingForInventory = true;
	SetActorEnableCollision(false);
	SetPhysicsEnabled(false, false);
}

void AMeropiaCookingItemActor::SetHoldingComponent(UMeropiaCookingHeldItemComponent* Component)
{
	HoldingComponent = Component;
	if (Component)
	{
		bPreparingForInventory = false;
	}
}

UMeropiaCookingHeldItemComponent* AMeropiaCookingItemActor::GetHoldingComponent() const
{
	return HoldingComponent.Get();
}

bool AMeropiaCookingItemActor::CanAutoReceive() const
{
	return !bPreparingForInventory && !HoldingComponent.IsValid() && bPhysicsEnabled;
}

void AMeropiaCookingItemActor::SetPhysicsEnabled(bool bIsHidden, bool bIsPhysicsEnabled)
{
	if (!HasAuthority())
	{
		return;
	}

	bPhysicsEnabled = bIsPhysicsEnabled;
	SetActorHiddenInGame(!bIsHidden); // 아이템을 들 때는 아이템을 숨긴다.	
	ApplyPhysicsEnabled();
	ForceNetUpdate();
}

void AMeropiaCookingItemActor::OnRep_PhysicsEnabled()
{
	ApplyPhysicsEnabled();
}

void AMeropiaCookingItemActor::ApplyPhysicsEnabled()
{
	if (!IsValid(ItemMesh))
	{
		return;
	}

	if (!bPhysicsEnabled)
	{
		if (ItemMesh->IsSimulatingPhysics())
		{
			ItemMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
			ItemMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}

		ItemMesh->SetSimulatePhysics(false);
		ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else // 물리를 활성화 하면 
	{
		SetActorEnableCollision(true);
		ItemMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		ItemMesh->WakeAllRigidBodies();		
	}
	
	ItemMesh->SetSimulatePhysics(bPhysicsEnabled);
	ItemMesh->SetEnableGravity(bPhysicsEnabled);
}

bool AMeropiaCookingItemActor::Launch(const FVector& Direction, float Speed)
{
	if (!HasAuthority() || !IsValid(ItemMesh) || Direction.IsNearlyZero() || Speed <= 0.f)
	{
		return false;
	}

	SetPhysicsEnabled(true, true);
	if (!bPhysicsEnabled)
	{
		// 물리 활성화 중 수신처가 아이템을 받았다면, 수신처가 설정한 비활성 상태를 확정한다.
		ApplyPhysicsEnabled();
		return true;
	}

	ItemMesh->AddImpulse(Direction.GetSafeNormal() * Speed, NAME_None, true);
	return true;
}

bool AMeropiaCookingItemActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
	{
		return false;
	}

	UMeropiaCookingHeldItemComponent* HeldItemComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
	if (!IsValid(HeldItemComponent) || HeldItemComponent->IsFull())
	{
		return false;
	}

	return HeldItemComponent->TryPickUp(this);
}

void AMeropiaCookingItemActor::OnDetectReceiver(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || !CanAutoReceive() || !IsValid(OtherActor) || OtherActor == this
		|| !OtherActor->Implements<UMeropiaCookingItemReceiverInterface>())
	{
		return;
	}

	IMeropiaCookingItemReceiverInterface::Execute_TryReceiveItem(OtherActor, this);
}

float AMeropiaCookingItemActor::ComputePlacePopScale(
	const float Elapsed, const float Duration, const float StartScale, const float Overshoot)
{
	if (Duration <= 0.f)
	{
		return 1.f;
	}

	const float T = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
	if (T >= 1.f)
	{
		return 1.f;
	}

	// 정점 위치. 테스트가 이 값을 그대로 참조하므로 함께 바꿔야 한다.
	constexpr float PeakRatio = 0.45f;

	if (T < PeakRatio)
	{
		// 빠르게 튀어나온다(ease-out).
		const float U = T / PeakRatio;
		const float Eased = 1.f - FMath::Pow(1.f - U, 2.f);
		return FMath::Lerp(StartScale, Overshoot, Eased);
	}

	// 천천히 제자리로 가라앉는다(ease-out).
	const float U = (T - PeakRatio) / (1.f - PeakRatio);
	const float Eased = 1.f - FMath::Pow(1.f - U, 2.f);
	return FMath::Lerp(Overshoot, 1.f, Eased);
}

/**
 * @brief 
 * @author 이성호
 * @details 테이블에 놓이는 순간 스케일 오버슛으로 "팟" 하고 등장시킨다. 현재 호출부는
		   	AMeropiaCookingCustomerTableActor::CreateCookingTimer 한 곳뿐이다.
		   	
		   	[260730] 조리대(Stove)/도마(CuttingBoard)에서 TryPutDown(GetActorTransform())이
		   	스케일까지 그대로 적용해 재료가 받는 액터의 스케일을 물려받던 기존 버그는
		   	TryPutDown이 OriginalItemScale로 스케일을 복원하도록 고쳐 해결되었다.
 */
void AMeropiaCookingItemActor::PlayPlacePopAnimation()
{
	if (!IsValid(ItemMesh) || PlacePopDuration <= 0.f)
	{
		return;
	}

	// 이전 연출이 끝나지 않은 상태에서 다시 호출되면 원본을 먼저 되돌린다.
	// 그러지 않으면 중간값을 원본으로 저장해 크기가 계속 줄어든다.
	if (bIsPlacePopPlaying)
	{
		ItemMesh->SetRelativeScale3D(PlacePopOriginalScale);
	}

	PlacePopOriginalScale = ItemMesh->GetRelativeScale3D();
	PlacePopElapsedSeconds = 0.f;
	bIsPlacePopPlaying = true;
	SetActorTickEnabled(true);
}

void AMeropiaCookingItemActor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bIsPlacePopPlaying)
	{
		return;
	}

	if (!IsValid(ItemMesh))
	{
		bIsPlacePopPlaying = false;
		SetActorTickEnabled(false);
		return;
	}

	PlacePopElapsedSeconds += DeltaSeconds;

	const float ScaleMultiplier = ComputePlacePopScale(
		PlacePopElapsedSeconds, PlacePopDuration, PlacePopStartScale, PlacePopOvershoot);
	ItemMesh->SetRelativeScale3D(PlacePopOriginalScale * ScaleMultiplier);

	if (PlacePopElapsedSeconds < PlacePopDuration)
	{
		return;
	}

	// 정확한 원본으로 복원한다. 배율 1을 곱한 값이 아니라 저장해 둔 값 자체를 쓴다.
	ItemMesh->SetRelativeScale3D(PlacePopOriginalScale);
	bIsPlacePopPlaying = false;
	SetActorTickEnabled(false);
}
