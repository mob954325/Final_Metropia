#include "MeropiaCookingCustomerTableActor.h"

#include "Blueprint/UserWidget.h"
#include "Components/ArrowComponent.h"
#include "Components/WidgetComponent.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "ItemSubsystem/Inv_ItemSubsystemTypes.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Cooking/CookingMoneyGainPopupWidget.h"

AMeropiaCookingCustomerTableActor::AMeropiaCookingCustomerTableActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	SceneRoot = CreateDefaultSubobject<USceneComponent>("SceneRoot");
	SetRootComponent(SceneRoot);
	
	RootMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Root Mesh Component"));
	RootMesh->SetupAttachment(SceneRoot);
	
	CustomerWaitLocationComponent = CreateDefaultSubobject<UArrowComponent>(TEXT("Customer Wait Location"));
	CustomerWaitLocationComponent->SetupAttachment(RootMesh);

	FoodPlacementLocationComponent = CreateDefaultSubobject<UArrowComponent>(TEXT("Food Placement Location"));
	FoodPlacementLocationComponent->SetupAttachment(RootMesh);

	RewardPopupWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("Reward Popup Widget"));
	RewardPopupWidget->SetupAttachment(RootMesh);
}

void AMeropiaCookingCustomerTableActor::BeginPlay()
{
	Super::BeginPlay();

	// UWidgetComponent가 만드는 UUserWidget은 기본적으로 Visible로 시작한다. 손님 캐릭터의
	// OrderViewerWidget/EmoteViewerWidget도 같은 이유로 BeginPlay에서 숨긴다(같은 패턴).
	// 여기서 숨기지 않으면 파생 WBP가 지정되는 순간부터 레벨 시작~첫 서빙 사이 내내
	// 이전 서빙의 +N 자리표시자가 상판 위에 떠 있게 된다. WBP가 아직 지정되지 않은
	// 테이블도 있을 수 있으므로 null을 가드한다.
	if (UUserWidget* RewardUserWidget = IsValid(RewardPopupWidget) ? RewardPopupWidget->GetUserWidgetObject() : nullptr)
	{
		RewardUserWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool AMeropiaCookingCustomerTableActor::TryReceiveItem_Implementation(AActor* ItemActor)
{
	if (!TryAcceptFoodItem(ItemActor))
	{
		return false;
	}

	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItemActor))
	{
		return false;
	}
	
	if (!CurrentCustomer)
	{
		return false; // 아직 손님이 않옴
	}
	
	if (CurrentCustomer->GetState() != EMetropiaCookingCustomerState::Waiting)
	{
		return false; // 아직 주문을 받을 상태가 아님
	}
	
	CookingItemActor->SetPhysicsEnabled(false);	
	CreateCookingTimer(ItemActor);

	return true;
}

/**
 * @brief 서빙된 요리 액터에서 음식 식별자를 꺼낸다.
 * @author 이성호
 * @details 식별자는 FInv_ItemBridgeFragment의 ExternalItemId다. Fragment가 없으면 NAME_None.
 */
FName AMeropiaCookingCustomerTableActor::GetServedFoodId(const AActor* ItemActor)
{
	const AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItemActor) || !IsValid(CookingItemActor->GetItemComponent()))
	{
		return NAME_None;
	}	

	const FInv_ItemManifest Manifest = CookingItemActor->GetItemComponent()->GetItemManifest();
	const FInv_ItemBridgeFragment* BridgeFragment = Manifest.GetFragmentOfType<FInv_ItemBridgeFragment>();
	if (!BridgeFragment)
	{
		return NAME_None;
	}

	return BridgeFragment->GetExternalItemId();
}

void AMeropiaCookingCustomerTableActor::CreateCookingTimer(AActor* ItemActor)
{
	// 음식을 테이블 위 지정 자리로 옮긴다(KAN-423). 두 진입 경로(TryReceiveItem / TryWorldInteract)가
	// 모두 이 함수를 거치므로 스냅은 여기 한 곳에만 둔다. 양쪽 모두 직전에 SetPhysicsEnabled(false)를
	// 호출하며, 순서가 뒤집히면 물리 시뮬레이션이 위치를 되돌린다.
	// 위치와 회전만 맞추고 스케일은 건드리지 않는다. TryPickUp이 손에 붙일 때
	// FAttachmentTransformRules::SnapToTargetIncludingScale을 쓰므로(MeropiaCookingHeldItemComponent.cpp:120)
	// 그 순간 상대 스케일이 이미 1로 리셋되고, 던지는 경로는 손 소켓의 월드 스케일을 물려받는다.
	// 즉 이 시점의 스케일은 이 함수가 정하는 게 아니라 픽업 경로가 남긴 값 그대로다.
	if (AMeropiaCookingItemActor* PlacedItem = Cast<AMeropiaCookingItemActor>(ItemActor))
	{
		const FTransform Placement = GetFoodPlacementTransform();
		PlacedItem->SetActorLocationAndRotation(Placement.GetLocation(), Placement.GetRotation());
		PlacedItem->PlayPlacePopAnimation();

		// 태그가 비어 있으면 서브시스템이 경고 로그를 남기므로 먼저 걸러낸다
		// (MetropiaNiagaraSubsystem.cpp:95).
		if (ServePopNiagaraTag.IsValid())
		{
			UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(
				this, ServePopNiagaraTag, Placement.GetLocation());
		}
	}

	// 음식을 받은 순간부터 식사 애님을 재생한다. 종료는 CompleteServing에서 한다.
	// 이 함수는 TryReceiveItem / TryWorldInteract 양쪽에서 호출되므로 여기 한 곳만 잡으면 된다.
	if (IsValid(CurrentCustomer))
	{
		CurrentCustomer->StartEatingAnimation();
	}

	FTimerHandle ServingTimerHandle;
	TWeakObjectPtr<AActor> WeakItemActor(ItemActor);
	TWeakObjectPtr<AMeropiaCookingCustomerTableActor> WeakThis(this);
	GetWorldTimerManager().SetTimer(
		ServingTimerHandle,
		FTimerDelegate::CreateLambda([WeakThis, WeakItemActor]()
		{
			if (WeakThis.IsValid() && WeakItemActor.IsValid())
			{
				WeakThis->CompleteServing(WeakItemActor.Get());
			}
		}),
		ServingDelaySeconds,
		false);
}

bool AMeropiaCookingCustomerTableActor::TryAcceptFoodItem(AActor* ItemActor) const
{
	const AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItemActor) || !IsValid(CookingItemActor->GetItemComponent()))
	{
		return false;
	}

	if (!FoodItemTag.IsValid())
	{
		return true;
	}

	return CookingItemActor->GetItemComponent()->GetItemManifest().GetItemType() == FoodItemTag;
}

void AMeropiaCookingCustomerTableActor::CompleteServing(AActor* ItemActor)
{
	// 식사 애님 종료. 주문이 안 맞아 아래에서 조기 반환하는 경로에서도 멈춰야 하므로 맨 앞에서 처리한다.
	if (IsValid(CurrentCustomer))
	{
		CurrentCustomer->StopEatingAnimation();
	}

	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (IsValid(CookingItemActor))
	{
		CookingItemActor->RefreshSalePrice();
	}

	const int32 SalePrice = IsValid(CookingItemActor) ? CookingItemActor->GetSalePrice() : 0;
	const FName ServedFoodId = GetServedFoodId(ItemActor);
	
	// ID 확인 및 손님 음식 ID 확인
	const bool bOrderMatched =	!ServedFoodId.IsNone()
								&& IsValid(CurrentCustomer)	
								&& CurrentCustomer->CheckOrder(ServedFoodId);

	if (IsValid(ItemActor))
	{
		ItemActor->Destroy();
	}	
	
	if (!bOrderMatched)
	{
		// bOrderMatched는 IsValid(CurrentCustomer)를 조건에 포함하므로, false라는
		// 사실만으로는 손님이 살아 있음이 보장되지 않는다.
		if (IsValid(CurrentCustomer))
		{
			CurrentCustomer->ShowEmote(EMetropiaCookingEmote::Sweat);
		}
		return;
	}

	CurrentCustomer->ShowEmote(EMetropiaCookingEmote::Happy);
	CurrentCustomer->SetState(EMetropiaCookingCustomerState::Leaving); // 먹었으니 떠남
	CurrentCustomer->LeaveTable();
	ClearCustomer();

	UWorld* World = GetWorld();
	if (AMeropiaCookingGameMode* GameMode = IsValid(World) ? Cast<AMeropiaCookingGameMode>(World->GetAuthGameMode()) : nullptr)
	{
		GameMode->AddScore(1);

		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_ServeSuccess, FVector::ZeroVector);
		if (SalePrice > 0)
		{
			UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_CoinGain, FVector::ZeroVector);
		}
		GameMode->SetMoney(GameMode->GetMoney() + SalePrice);

		if (UCookingMoneyGainPopupWidget* RewardWidget = IsValid(RewardPopupWidget)
			? Cast<UCookingMoneyGainPopupWidget>(RewardPopupWidget->GetUserWidgetObject())
			: nullptr)
		{
			// 보이기/숨기기를 ShowGain 한 곳에서 맡는다. 예전엔 여기서 먼저 켰는데,
			// SalePrice가 0이라 ShowGain이 조기 반환하면 애니메이션이 재생되지 않아
			// HandleRiseAndFadeFinished도 안 불리고 팝업이 켜진 채로 눌러붙었다.
			RewardWidget->ShowGain(SalePrice);
		}
	}
}

bool AMeropiaCookingCustomerTableActor::IsEmpty() const
{
	return CurrentCustomer == nullptr;
}

void AMeropiaCookingCustomerTableActor::SetCustomer(AMetropiaCookingCustomerCharacter* NewCustomer)
{
	if (!NewCustomer)
	{
		return;
	}
	
	UE_LOG(LogTemp, Display, TEXT("Set Customer to table"));
	
	CurrentCustomer = NewCustomer; 
	NewCustomer->SetAssignedTable(this);
}

void AMeropiaCookingCustomerTableActor::ClearCustomer()
{
	if (CurrentCustomer)
	{
		CurrentCustomer = nullptr;
	}
}

FTransform AMeropiaCookingCustomerTableActor::GetCustomerWaitTransform() const
{
	if (IsValid(CustomerWaitLocationComponent))
	{
		return CustomerWaitLocationComponent->GetComponentTransform();
	}
	
	return GetActorTransform();   // 앵커가 없으면 테이블 자체 위치로 대체
}

FTransform AMeropiaCookingCustomerTableActor::ComputeFoodPlacementTransform(
	const FTransform* AnchorTransform, const FTransform& ActorTransform)
{
	const FTransform& Source = AnchorTransform ? *AnchorTransform : ActorTransform;
	return FTransform(Source.GetRotation(), Source.GetLocation(), FVector::OneVector);
}

FTransform AMeropiaCookingCustomerTableActor::GetFoodPlacementTransform() const
{
	if (IsValid(FoodPlacementLocationComponent))
	{
		const FTransform AnchorTransform = FoodPlacementLocationComponent->GetComponentTransform();
		return ComputeFoodPlacementTransform(&AnchorTransform, GetActorTransform());
	}

	return ComputeFoodPlacementTransform(nullptr, GetActorTransform());
}

bool AMeropiaCookingCustomerTableActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
	{
		return false;
	}

	UMeropiaCookingHeldItemComponent* HeldItemComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
	if (!IsValid(HeldItemComponent))
	{
		return false;
	}
	
	// GetActorTransform()을 넘기면 테이블 액터의 스케일이 음식에 그대로 적용된다(기존 버그).
	// 또 스냅 전 한 프레임 동안 잘못된 자리에 보인다.
	AActor* PlacedActor = HeldItemComponent->TryPutDown(GetFoodPlacementTransform());
	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(PlacedActor);
	if (!IsValid(CookingItemActor))
	{
		return false;
	}
	
	if (!CurrentCustomer)
	{
		return false; // 아직 손님이 않옴
	}
	
	if (CurrentCustomer->GetState() != EMetropiaCookingCustomerState::Waiting)
	{
		return false; // 아직 주문을 받을 상태가 아님
	}
	
	CookingItemActor->SetPhysicsEnabled(false);	
	CreateCookingTimer(CookingItemActor);
	
	return true;
}
