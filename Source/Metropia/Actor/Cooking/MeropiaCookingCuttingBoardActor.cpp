#include "MeropiaCookingCuttingBoardActor.h"

#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingProgressWidgetComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"

AMeropiaCookingCuttingBoardActor::AMeropiaCookingCuttingBoardActor()
{
	PrimaryActorTick.bCanEverTick = false;
		
	SceneRoot = CreateDefaultSubobject<USceneComponent>("SceneRoot");
	SetRootComponent(SceneRoot);
	
	TableMesh = CreateDefaultSubobject<UStaticMeshComponent>("TableMesh");
	TableMesh->SetupAttachment(SceneRoot);
	
	CuttingBoardMesh = CreateDefaultSubobject<UStaticMeshComponent>("CuttingBoardMesh");
	CuttingBoardMesh->SetupAttachment(TableMesh);
	
	ProgressWidget = CreateDefaultSubobject<UMeropiaCookingProgressWidgetComponent>("ProgressWidget");
	ProgressWidget->SetupAttachment(CuttingBoardMesh);

	// 어떤 재료를 놓아야 하는지 보여주는 아이콘.
	// 콜리전을 끄지 않으면 F키 오버랩 후보에 위젯 컴포넌트까지 걸릴 수 있다.
	GuideIconWidget = CreateDefaultSubobject<UWidgetComponent>("GuideIconWidget");
	GuideIconWidget->SetupAttachment(CuttingBoardMesh);
	GuideIconWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMeropiaCookingCuttingBoardActor::BeginPlay()
{
	Super::BeginPlay();

	// 아이콘은 로컬 시각 요소다. HasAuthority()로 가드하면 클라이언트에서 빈 아이콘이 남는다.
	RefreshGuideIcon();
	UpdateGuideIconVisibility();
}

bool AMeropiaCookingCuttingBoardActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	// 1. 재료에 따라 반환할 아이템을 선택한다.
	// 2. 도마에는 무조건 김밥만 놓는다. (1에서 선택한 김밥을 놓음)
	// 3. 상호작용이 끝나면 플레이어에게 김밥을 준다.
	if (!IsValid(Interactor))
	{
		return false;
	}

	UMeropiaCookingHeldItemComponent* HeldItemComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
	if (!IsValid(HeldItemComponent))
	{
		return false;
	}
	
	
	switch (State)
	{
	case EMeropiaCookingCuttingBoardState::Empty:
		{
			// AActor* PlacedActor = HeldItemComponent->TryPutDown(GetActorTransform());
			
			// 기존 손에 잡은거 인터렉션
			// 플레이어가 가진 아이템을 가지고 아이템을 선택한다.
			AMeropiaCookingItemActor* resultKimbapItemActor = CheckIngredient(HeldItemComponent);
			if (resultKimbapItemActor)
			{
				HeldItemComponent->ClearHeldItems();
				PutActorOnItemPositionOffset(resultKimbapItemActor);
				return true;
			}
			
			return false;
		}
	case EMeropiaCookingCuttingBoardState::IngredientPlaced:
		{			
			AdvanceChopProgress();			
			ShakeCamera(Interactor);
			return true;
		}
	case EMeropiaCookingCuttingBoardState::Chopped:
		{
			if (HeldItemComponent->IsHolding() || !HeldItemComponent->TryPickUp(PlacedItemActor))
			{
				return false;
			}
			PlacedItemActor = nullptr;
			SetState(EMeropiaCookingCuttingBoardState::Empty);
			ChopProgress = 0;
			return true;
		}
	case EMeropiaCookingCuttingBoardState::Failed:
		{
			if (!IsValid(PlacedItemActor))
			{
				ChopProgress = 0;
				SetState(EMeropiaCookingCuttingBoardState::Empty);
				return false;
			}

			if (TryReplaceWithChoppedItem())
			{
				SetState(EMeropiaCookingCuttingBoardState::Chopped);
				return true;
			}

			if (HeldItemComponent->IsHolding() || !HeldItemComponent->TryPickUp(PlacedItemActor))
			{
				return false;
			}

			PlacedItemActor = nullptr;
			ChopProgress = 0;
			SetState(EMeropiaCookingCuttingBoardState::Empty);
			return true;
		}
	}

	return false;
}

bool AMeropiaCookingCuttingBoardActor::TryReceiveItem_Implementation(AActor* ItemActor)
{
	if (State != EMeropiaCookingCuttingBoardState::Empty)
	{
		return false;
	}
	
	return TryAcceptRawIngredient(ItemActor);
}

bool AMeropiaCookingCuttingBoardActor::CanAcceptItemType(
	const FGameplayTag ItemType) const
{
	return State == EMeropiaCookingCuttingBoardState::Empty
		&& ItemType.IsValid()
		&& (!RawIngredientTag.IsValid()
			|| ItemType.MatchesTag(RawIngredientTag));
}

void AMeropiaCookingCuttingBoardActor::PutActorOnItemPositionOffset(AMeropiaCookingItemActor* ItemActor)
{
	FVector ItemPosition = CuttingBoardMesh->GetComponentLocation() + ItemPositionOffset;
	
	ItemActor->SetPhysicsEnabled(true, false);
	ItemActor->SetActorLocation(ItemPosition);
	PlacedItemActor = ItemActor;
	SetState(EMeropiaCookingCuttingBoardState::IngredientPlaced);
	ChopProgress = 0;
}

bool AMeropiaCookingCuttingBoardActor::TryAcceptRawIngredient(AActor* ItemActor)
{
	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItemActor) || !IsValid(CookingItemActor->GetItemComponent()))
	{
		return false;
	}

	if (!CanAcceptItemType(CookingItemActor->GetItemComponent()->GetItemManifest().GetItemType()))
	{
		return false;
	}

	PutActorOnItemPositionOffset(CookingItemActor);
	return true;
}

void AMeropiaCookingCuttingBoardActor::AdvanceChopProgress()
{
	if (!HasAuthority())
	{
		return;
	}

	++ChopProgress;
	UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_Chop, FVector::ZeroVector);
	UE_LOG(LogTemp, Display, TEXT("Chop Progress : %d"), ChopProgress);
	if (ChopProgress < ChopPressesRequired)
	{
		return;
	}

	//if (TryReplaceWithChoppedItem())
	//{
	//	SetState(EMeropiaCookingCuttingBoardState::Chopped);
	//}
	if (!IsValid(PlacedItemActor))
	{
		ChopProgress = 0;
		SetState(EMeropiaCookingCuttingBoardState::Empty);
	}
	else 
	{
		SetState(EMeropiaCookingCuttingBoardState::Chopped);
		// SetState(EMeropiaCookingCuttingBoardState::Failed);
	}	
}

bool AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem()
{
	AMeropiaCookingItemActor* OriginalItem = Cast<AMeropiaCookingItemActor>(PlacedItemActor);
	UClass* ReplacementClass = IsValid(OriginalItem) ? OriginalItem->ChoppedItemActorClass.Get() : nullptr;

	if (!HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem requires authority. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	if (!IsValid(OriginalItem))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem has no valid original item. Item=%s Class=%s"),
			*GetNameSafe(PlacedItemActor), *GetNameSafe(ReplacementClass));
		return false;
	}

	if (!ReplacementClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem ChoppedItemActorClass is not set. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem has no valid world. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMeropiaCookingItemActor* ReplacementItem = World->SpawnActor<AMeropiaCookingItemActor>(
		ReplacementClass,
		OriginalItem->GetActorTransform(),
		SpawnParameters);
	if (!IsValid(ReplacementItem))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem failed to spawn replacement. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	ReplacementItem->SetPhysicsEnabled(true, false);
	PlacedItemActor = ReplacementItem;
	OriginalItem->Destroy();
	return true;
}

void AMeropiaCookingCuttingBoardActor::ShakeCamera(AActor* Interactor)
{
	APawn* InteractorPawn = Cast<APawn>(Interactor);
	if (!InteractorPawn)
	{
		return;
	}
	
	APlayerController* PlayerController = Cast<APlayerController>(InteractorPawn->GetController());
	if (!PlayerController)
	{
		return;
	}
	
	APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager;
	if (!CameraManager)
	{
		return;
	}
	
	if (ChopCameraShakeClass)
	{
		CameraManager->StartCameraShake(ChopCameraShakeClass, ChopShakeScale);		
	}
}

/**
 * @brief 플레이어가 들고 있는 아이템을 확인하는 함수
 * @param heldComp 플레이어가 가지고 있는 HeldComponent
 */
AMeropiaCookingItemActor* AMeropiaCookingCuttingBoardActor::CheckIngredient(UMeropiaCookingHeldItemComponent* heldComp)
{
	if (!heldComp)
	{
		return nullptr;
	}
	
	TArray<AMeropiaCookingItemActor*> heldItems = heldComp->GetHeldAllItem();
	
	// 들고 있는 아이템 태그의 종류를 알아낸다.
	int vegitableCount = 0;
	int meatCount = 0;
	int KimbapCount = 0;
	
	for (AMeropiaCookingItemActor* item : heldItems)
	{
		FGameplayTag itemTag = item->GetItemComponent()->GetItemManifest().GetItemType();
		if (itemTag.MatchesTag(KimbapIngredientTag))
		{
			KimbapCount++;
		}
		else if (itemTag.MatchesTag(MeatIngredientTag))
		{
			meatCount++;			
		}
		else if (itemTag.MatchesTag(VegetableIngredientTag))
		{
			vegitableCount++;
		}
	}
	
	return GetCookingItem(KimbapCount, meatCount, vegitableCount);
}

AMeropiaCookingItemActor* AMeropiaCookingCuttingBoardActor::GetCookingItem(int kimbapCount, int meatCount, int vegitableCount)
{
	if (!HasAuthority() || kimbapCount != 1 || meatCount < 0 || vegitableCount < 0)
	{
		return nullptr;
	}
	
	// 각 김밥 에셋 설정 확인
	if (!VegitableMeatKimbap)
	{
		UE_LOG(LogTemp, Error, TEXT("VegitableMeatkimbap is not set."));
		return nullptr;
	}
	
	if (!MeatKimbap)
	{
		UE_LOG(LogTemp, Error, TEXT("Meatkimbap is not set."));		
		return nullptr;
	}
	
	if (!VegitableKimbap)
	{
		UE_LOG(LogTemp, Error, TEXT("Vegitablekimbap is not set."));				
		return nullptr;
	}
	
	if (!NormalKimbap)
	{
		UE_LOG(LogTemp, Error, TEXT("NormalKimbap is not set."));		
		return nullptr;
	}

	// 종류에 따라서 김밥 반환
	TSubclassOf<AMeropiaCookingItemActor> CookingItemClass;
	const bool bHasMeat = meatCount > 0;
	const bool bHasVegetable = vegitableCount > 0;

	if (bHasMeat && bHasVegetable)
	{
		CookingItemClass = VegitableMeatKimbap;
	}
	else if (bHasMeat)
	{
		CookingItemClass = MeatKimbap;
	}
	else if (bHasVegetable)
	{
		CookingItemClass = VegitableKimbap;
	}
	else
	{
		CookingItemClass = NormalKimbap;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World) || !CookingItemClass)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<AMeropiaCookingItemActor>(
		CookingItemClass,
		GetActorTransform(),
		SpawnParameters);
}

float AMeropiaCookingCuttingBoardActor::ComputeChopProgressRatio(const int32 Progress, const int32 Required) const
{
	if (Required <= 0)
	{
		return 0.f;
	}

	return FMath::Clamp(static_cast<float>(Progress) / static_cast<float>(Required), 0.f, 1.f);
}

float AMeropiaCookingCuttingBoardActor::GetCookingProgressRatio_Implementation() const
{
	return ComputeChopProgressRatio(ChopProgress, ChopPressesRequired);
}

bool AMeropiaCookingCuttingBoardActor::IsCookingProgressActive_Implementation() const
{
	return State == EMeropiaCookingCuttingBoardState::IngredientPlaced;
}

bool AMeropiaCookingCuttingBoardActor::RefreshGuideIcon()
{
	if (!IsValid(GuideIconWidget))
	{
		return false;
	}

	UTexture2D* Icon = UMetropiaBlueprintFunctionLibrary::FindCatalogIconFromActorClass(GuideItemActorClass);
	if (!Icon)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingCuttingBoardActor::RefreshGuideIcon found no icon fragment. Class=%s Actor=%s"),
			*GetNameSafe(GuideItemActorClass),
			*GetNameSafe(this));
		return false;
	}

	// UWidgetComponent가 아직 유저 위젯을 만들지 않았을 수 있으므로 한 번 더 시도한다.
	// 아이콘은 한 번만 설정하면 되는 값이라, 여기서 포기하면 영구히 빈 아이콘으로 남는다.
	UUserWidget* UserWidget = GuideIconWidget->GetUserWidgetObject();
	if (!UserWidget)
	{
		GuideIconWidget->InitWidget();
		UserWidget = GuideIconWidget->GetUserWidgetObject();
	}

	UWorldIconWidget* IconWidget = Cast<UWorldIconWidget>(UserWidget);
	if (!IconWidget)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingCuttingBoardActor::RefreshGuideIcon could not resolve a UWorldIconWidget. "
				"Set GuideIconWidget's WidgetClass to a UWorldIconWidget based WBP. Actor=%s"),
			*GetNameSafe(this));
		return false;
	}

	IconWidget->SetIcon(Icon);
	return true;
}

void AMeropiaCookingCuttingBoardActor::SetState(const EMeropiaCookingCuttingBoardState NewState)
{
	State = NewState;
	UpdateGuideIconVisibility();
}

void AMeropiaCookingCuttingBoardActor::UpdateGuideIconVisibility()
{
	if (IsValid(GuideIconWidget))
	{
		GuideIconWidget->SetVisibility(State != EMeropiaCookingCuttingBoardState::Empty);
	}
}
