/*
* [261021] 손님 퇴장 전에 서빙 성공 여부를 기록해 주문 카드 퇴장 연출에 전달
* @date 2026-10-21
*/

#include "MeropiaCookingCustomerTableActor.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Components/Cooking/MetropiaCookingCoinRewardComponent.h"

#include "Blueprint/UserWidget.h"
#include "Components/BillboardComponent.h"
#include "Components/SplineComponent.h"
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
	
	CustomerWaitLocationComponent = CreateDefaultSubobject<UBillboardComponent>(TEXT("Customer Wait Location"));
	CustomerWaitLocationComponent->SetupAttachment(RootMesh);

	FoodPlacementLocationComponent = CreateDefaultSubobject<UBillboardComponent>(TEXT("Food Placement Location"));
	FoodPlacementLocationComponent->SetupAttachment(RootMesh);

	RewardPopupWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("Reward Popup Widget"));
	RewardPopupWidget->SetupAttachment(RootMesh);
	
	CustomerWaitSplineComponent = CreateDefaultSubobject<USplineComponent>(TEXT("Customer Wait Spline"));
	CustomerWaitSplineComponent->SetupAttachment(RootMesh);
	
	FocusOverlayMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Overlay Mesh Component"));
	FocusOverlayMeshComponent->SetupAttachment(RootMesh);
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
	if (!CanStartServing() || !TryAcceptFoodItem(ItemActor))
	{
		return false;
	}

	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItemActor) || !CookingItemActor->CanAutoReceive())
	{
		return false;
	}
	
	// 물리 및 연출 처리 전에 자리를 점유한다.
	ServingItemActor = CookingItemActor;
	ServingInteractor = CookingItemActor->GetInstigator();
	CookingItemActor->SetPhysicsEnabled(true, false);	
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

bool AMeropiaCookingCustomerTableActor::CanStartServing() const
{
	return HasAuthority()
		&& bIsCustomerReached
		&& IsValid(CurrentCustomer)
		&& CurrentCustomer->GetState() == EMetropiaCookingCustomerState::Waiting
		&& ServingItemActor == nullptr
		&& !GetWorldTimerManager().TimerExists(ServingTimerHandle);
}

void AMeropiaCookingCustomerTableActor::CreateCookingTimer(AActor* ItemActor)
{
	if (AMeropiaCookingItemActor* PlacedItem = Cast<AMeropiaCookingItemActor>(ItemActor))
	{
		const FTransform Placement = GetFoodPlacementTransform();
		PlacedItem->SetActorLocationAndRotation(Placement.GetLocation(), Placement.GetRotation());
		PlacedItem->PlayPlacePopAnimation();
		
		if (ServePopNiagaraTag.IsValid())
		{
			UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(this, ServePopNiagaraTag, Placement.GetLocation());
		}
	}

	// 음식을 받은 순간부터 식사 애님을 재생한다. 종료는 CompleteServing에서 한다.
	// 이 함수는 TryReceiveItem / TryWorldInteract 양쪽에서 호출되므로 여기 한 곳만 잡으면 된다.
	if (IsValid(CurrentCustomer))
	{
		CurrentCustomer->StartEatingAnimation();
	}

	TWeakObjectPtr<AActor> WeakItemActor(ItemActor);
	TWeakObjectPtr<AMeropiaCookingCustomerTableActor> WeakThis(this);
	GetWorldTimerManager().SetTimer(
		ServingTimerHandle,
		FTimerDelegate::CreateLambda([WeakThis, WeakItemActor]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->CompleteServing(WeakItemActor.Get());
			}
		}),
		FMath::Max(ServingDelaySeconds, KINDA_SMALL_NUMBER),
		false);
}

bool AMeropiaCookingCustomerTableActor::TryAcceptFoodItem(AActor* ItemActor) const
{
	const AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItemActor) || !IsValid(CookingItemActor->GetItemComponent()))
	{
		return false;
	}

	const FGameplayTag FoodRootTag = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Foods"), false);
	const FGameplayTag ItemType = CookingItemActor->GetItemComponent()->GetItemManifest().GetItemType();
	// 설정 태그가 비어 있어도 재료를 음식으로 수락하지 않는다.
	return FoodRootTag.IsValid() && ItemType.MatchesTag(FoodRootTag)
		&& (!FoodItemTag.IsValid() || ItemType.MatchesTag(FoodItemTag));
}

void AMeropiaCookingCustomerTableActor::CompleteServing(AActor* ItemActor)
{
	// 취소되거나 다른 음식에 대한 완료 요청은 현재 서빙을 변경하지 않는다.
	AActor* ExpectedItem = IsValid(ServingItemActor) ? ServingItemActor.Get() : nullptr;
	if (!ServingItemActor || ItemActor != ExpectedItem)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(ServingTimerHandle);
	if (!IsValid(CurrentCustomer))
	{
		if (IsValid(ItemActor))
		{
			ItemActor->Destroy();
		}
		ClearCustomer();
		return;
	}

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
	// 손님 퇴장과 테이블 초기화 전에 분출 위치와 수집 대상을 보관한다.
	const FVector CoinOrigin = CurrentCustomer->GetActorTransform().TransformPosition(CurrentCustomer->CoinSpawnOffset);
	AActor* RewardTarget = ServingInteractor.Get();
	if (!IsValid(RewardTarget) || RewardTarget->IsActorBeingDestroyed())
	{
		RewardTarget = UGameplayStatics::GetPlayerPawn(this, 0);
	}
	
	// ID 확인 및 손님 음식 ID 확인
	const bool bOrderMatched =	!ServedFoodId.IsNone()
								&& IsValid(CurrentCustomer)	
								&& CurrentCustomer->CheckOrder(ServedFoodId);
	const int32 CoinCount = bOrderMatched ? CurrentCustomer->GetRandomRewardCoinCount() : 0;

	if (IsValid(ItemActor))
	{
		ItemActor->Destroy();
	}	
	
	// 성공 및 실패 반응
	CurrentCustomer->SetState(EMetropiaCookingCustomerState::Leaving); // 먹었으니 떠남
	// 퇴장 델리게이트를 받은 주문 카드가 결과별 퇴장 애니메이션을 고르도록 먼저 기록한다.
	CurrentCustomer->SetServeSucceeded(bOrderMatched);
	CurrentCustomer->LeaveTable();	
	if (!bOrderMatched)
	{
		CurrentCustomer->ShowEmote(EMetropiaCookingEmote::Sweat);
	}
	else
	{
		CurrentCustomer->ShowEmote(EMetropiaCookingEmote::Happy);
	}
	ClearCustomer();
	
	// 성공 시 돈과 점수를 추가한다.
	UWorld* World = GetWorld();
	if (AMeropiaCookingGameMode* GameMode = IsValid(World) ? Cast<AMeropiaCookingGameMode>(World->GetAuthGameMode()) : nullptr)
	{
		if (bOrderMatched) // 성공 내용 
		{
			GameMode->AddScore(1);		
			UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_ServeSuccess, FVector::ZeroVector);
			GameMode->RecordItemSale(ServedFoodId, SalePrice);
			GameMode->CoinRewardComponent->SpawnSaleReward(SalePrice, CoinCount, CoinOrigin, RewardTarget);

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
		else
		{
			// 실패 내용	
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
}

void AMeropiaCookingCustomerTableActor::ClearCustomer()
{
	OnCustomerLeave();
	CurrentCustomer = nullptr;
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

void AMeropiaCookingCustomerTableActor::OnCustomerReached()
{
	bIsCustomerReached = true;
}

void AMeropiaCookingCustomerTableActor::OnCustomerLeave()
{	
	// 서빙 타이머 제거.
	if (FTimerManager& TimerManager = GetWorldTimerManager(); TimerManager.TimerExists(ServingTimerHandle))
	{
		TimerManager.ClearTimer(ServingTimerHandle);
	}
	
	if (IsValid(CurrentCustomer))
	{
		CurrentCustomer->StopEatingAnimation();
	}
	if (IsValid(ServingItemActor))
	{
		ServingItemActor->Destroy();
	}
	ServingItemActor = nullptr;
	ServingInteractor.Reset();
	bIsCustomerReached = false;
}

FVector AMeropiaCookingCustomerTableActor::GetWorldWaitSplinePointLocation(int32 index) const
{
	FVector resultLocation = CustomerWaitSplineComponent->GetLocationAtSplinePoint(index, ESplineCoordinateSpace::Type::World);	
	return resultLocation;
}

int AMeropiaCookingCustomerTableActor::GetNextWaitSplinePointIndex() const
{
	return NextWaitSplinePointIndex;
}

void AMeropiaCookingCustomerTableActor::IncreaseNextIndex()
{
	if (!CustomerWaitSplineComponent)
	{
		UE_LOG(LogTemp, Log, TEXT("CustomerWaitSplineComponent is nullptr"));
		return;
	}
	
	int32 MaxIndex = CustomerWaitSplineComponent->GetNumberOfSplinePoints();	
	NextWaitSplinePointIndex = FMath::Clamp(++NextWaitSplinePointIndex, 0, MaxIndex);
}

void AMeropiaCookingCustomerTableActor::DecreaseNextIndex()
{
	if (!CustomerWaitSplineComponent)
	{
		UE_LOG(LogTemp, Log, TEXT("CustomerWaitSplineComponent is nullptr"));
		return;
	}
	
	int32 MaxIndex = CustomerWaitSplineComponent->GetNumberOfSplinePoints();	
	NextWaitSplinePointIndex = FMath::Clamp(--NextWaitSplinePointIndex, 0, MaxIndex);
}

void AMeropiaCookingCustomerTableActor::ClearWaitIndex()
{
	NextWaitSplinePointIndex = 0;
}

bool AMeropiaCookingCustomerTableActor::IsWaitLineIsFull() const
{
	if (!CustomerWaitSplineComponent)
	{
		UE_LOG(LogTemp, Log, TEXT("CustomerWaitSplineComponent is nullptr"));
		return true;
	}
	
	int32 PointsNum = CustomerWaitSplineComponent->GetNumberOfSplinePoints();	
	return NextWaitSplinePointIndex >= PointsNum;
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

/*bool AMeropiaCookingCustomerTableActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	return TryServeHeldFood(Interactor, CurrentCustomer);
}*/

bool AMeropiaCookingCustomerTableActor::TryServeHeldFood(AActor* Interactor, AMetropiaCookingCustomerCharacter* ExpectedCustomer)
{
	if (!IsValid(ExpectedCustomer) || CurrentCustomer != ExpectedCustomer || !CanStartServing())
	{
		return false;
	}
	
	if (!IsValid(Interactor))
	{
		return false;
	}

	UMeropiaCookingHeldItemComponent* HeldItemComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
	if (!IsValid(HeldItemComponent))
	{
		return false;
	}
	
	AMeropiaCookingItemActor* HeldFood = nullptr;
	for (AMeropiaCookingItemActor* HeldItem : HeldItemComponent->GetHeldAllItem())
	{
		if (TryAcceptFoodItem(HeldItem))
		{
			HeldFood = HeldItem;
			break;
		}
	}
	if (!IsValid(HeldFood))
	{
		return false;
	}

	// 보유 변경 알림 중 재진입해도 다른 음식이 들어오지 않도록 먼저 점유한다.
	ServingItemActor = HeldFood;
	ServingInteractor = Interactor;
	if (!HeldItemComponent->TryReleaseItem(HeldFood))
	{
		ServingItemActor = nullptr;
		ServingInteractor.Reset();
		return false;
	}

	HeldFood->SetPhysicsEnabled(true, false);
	CreateCookingTimer(HeldFood);
	
	return true;
}

/*void AMeropiaCookingCustomerTableActor::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	if (!FocusOverlayMeshComponent || !FocusOverlayMaterial)
	{
		return;
	}
	
	if (bFocused)
	{
		FocusOverlayMeshComponent->SetOverlayMaterial(FocusOverlayMaterial);		
	}
	else
	{
		FocusOverlayMeshComponent->SetOverlayMaterial(nullptr);		
	}
}*/