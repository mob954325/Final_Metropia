#include "MeropiaCookingCuttingBoardActor.h"

#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/CollisionChannels.h"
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

	// F키 상호작용/포커스 대상은 ECC_ItemTrace로 찾는다(AMetropiaItemSpawner와 동일). BP에 저장된 응답이
	// Ignore/Overlap이면 포커스 후보에서 빠지거나 불안정하므로, BP 설정과 무관하게 메시가 항상 막도록 보장한다.
	for (UStaticMeshComponent* Mesh : { TableMesh.Get(), CuttingBoardMesh.Get() })
	{
		if (IsValid(Mesh))
		{
			Mesh->SetCollisionResponseToChannel(ECC_ItemTrace, ECR_Block);

			// 포커스 오버레이(MI_FocusOverlay)는 Translucent라 Nanite 메시에는 그려지지 않는다.
			// 에셋은 그대로 두고 이 컴포넌트만 폴백 메시로 그려 오버레이가 보이게 한다.
			if (!Mesh->IsDisallowNanite())
			{
				Mesh->bDisallowNanite = true;
				Mesh->MarkRenderStateDirty();
			}
		}
	}

	// 아이콘은 로컬 시각 요소다. HasAuthority()로 가드하면 클라이언트에서 빈 아이콘이 남는다.
	RefreshGuideIcon();
	UpdateGuideIconVisibility();
}

void AMeropiaCookingCuttingBoardActor::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	// 이전 포커스 대상의 구독은 항상 정리한다. 포커스가 다른 플레이어로 바뀌어도 한 곳만 구독하도록 하기 위해서다.
	UnbindFocusedHeldComponent();
	bIsFocused = bFocused;

	if (bFocused && IsValid(Interactor))
	{
		FocusedHeldComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
		if (FocusedHeldComponent.IsValid())
		{
			FocusedHeldComponent->OnHeldItemChangedNative.AddUniqueDynamic(this, &ThisClass::RefreshFocusHighlight);
		}
	}

	RefreshFocusHighlight();
}

void AMeropiaCookingCuttingBoardActor::UnbindFocusedHeldComponent()
{
	if (FocusedHeldComponent.IsValid())
	{
		FocusedHeldComponent->OnHeldItemChangedNative.RemoveDynamic(this, &ThisClass::RefreshFocusHighlight);
	}
	FocusedHeldComponent.Reset();
}

void AMeropiaCookingCuttingBoardActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindFocusedHeldComponent();
	Super::EndPlay(EndPlayReason);
}

void AMeropiaCookingCuttingBoardActor::RefreshFocusHighlight()
{
	// 포커스 중이면서 그 플레이어가 지금 조합(조리)할 수 있을 때만 하이라이트한다.
	const bool bCanCook = bIsFocused && FocusedHeldComponent.IsValid() && CanCook(FocusedHeldComponent->GetOwner());
	UMaterialInterface* OverlayMaterial = bCanCook ? FocusOverlayMaterial.Get() : nullptr;
	if (IsValid(TableMesh))
	{
		TableMesh->SetOverlayMaterial(OverlayMaterial);
	}
	if (IsValid(CuttingBoardMesh))
	{
		CuttingBoardMesh->SetOverlayMaterial(OverlayMaterial);
	}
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
			AdvanceChopProgress(Interactor);			
			ShakeCamera(Interactor);
			return true;
		}
	case EMeropiaCookingCuttingBoardState::Chopped:
		{
			// 완료 즉시 바로 플레이어가 가져간다 (261006 : 이성호)
			/*if (HeldItemComponent->IsHolding() || !HeldItemComponent->TryPickUp(PlacedItemActor))
			{
				return false;
			}
			PlacedItemActor = nullptr;
			SetState(EMeropiaCookingCuttingBoardState::Empty);
			ChopProgress = 0;*/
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

void AMeropiaCookingCuttingBoardActor::AdvanceChopProgress(AActor* Interactor)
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
	
	// 손질 완료
	UMeropiaCookingHeldItemComponent* HeldItemComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
	if (!IsValid(HeldItemComponent))
	{
		UE_LOG(LogTemp, Error, TEXT("MeropiaCookingCuttingBoardActor::AdvanceChopProgress : interactor has no UMeropiaCookingHeldItemComponent"));
		return;
	}
	if (HeldItemComponent->IsHolding() || !HeldItemComponent->TryPickUp(PlacedItemActor))
	{
		UE_LOG(LogTemp, Error, TEXT("MeropiaCookingCuttingBoardActor::AdvanceChopProgress : interactor failed to pick up item"));
		return;
	}
	PlacedItemActor = nullptr;
	SetState(EMeropiaCookingCuttingBoardState::Empty);
	ChopProgress = 0;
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
AMeropiaCookingItemActor* AMeropiaCookingCuttingBoardActor::CheckIngredient(UMeropiaCookingHeldItemComponent* HeldComponent)
{
	const TSubclassOf<AMeropiaCookingItemActor> CookingItemClass = ResolveCookingItemClass(HeldComponent);
	UWorld* World = GetWorld();
	if (!HasAuthority() || !CookingItemClass || !IsValid(World))
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<AMeropiaCookingItemActor>(CookingItemClass, GetActorTransform(), SpawnParameters);
}

TSubclassOf<AMeropiaCookingItemActor> AMeropiaCookingCuttingBoardActor::ResolveCookingItemClass(
	const UMeropiaCookingHeldItemComponent* HeldComponent) const
{
	if (!IsValid(HeldComponent))
	{
		return nullptr;
	}

	int32 KimbapCount = 0;
	bool bHasVegetable = false;
	bool bHasMeat = false;
	bool bHasEctoplasm = false;
	for (AMeropiaCookingItemActor* Item : HeldComponent->GetHeldAllItem())
	{
		if (!IsValid(Item) || !IsValid(Item->GetItemComponent()))
		{
			return nullptr;
		}
		const FGameplayTag ItemTag = Item->GetItemComponent()->GetItemManifest().GetItemType();
		if (ItemTag.MatchesTag(KimbapIngredientTag))
		{
			++KimbapCount;
		}
		else if (ItemTag.MatchesTag(VegetableIngredientTag))
		{
			bHasVegetable = true;
		}
		else if (ItemTag.MatchesTag(MeatIngredientTag))
		{
			bHasMeat = true;
		}
		else if (ItemTag.MatchesTag(EctoplasmIngredientTag))
		{
			bHasEctoplasm = true;
		}
		else
		{
			// 알 수 없는 재료나 완성품을 조합에 섞어 소비하지 않는다.
			return nullptr;
		}
	}

	if (KimbapCount != 1 || (bHasVegetable && bHasEctoplasm))
	{
		return nullptr;
	}
	if (bHasVegetable)
	{
		return bHasMeat ? VegitableMeatKimbap : VegitableKimbap;
	}
	if (bHasEctoplasm)
	{
		return bHasMeat ? MeatEctoplasmKimbap : EctoplasmKimbap;
	}
	return bHasMeat ? MeatKimbap : NormalKimbap;
}

bool AMeropiaCookingCuttingBoardActor::CanCook(AActor* Interactor) const
{
	const UMeropiaCookingHeldItemComponent* HeldComponent = IsValid(Interactor)
		? Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>() : nullptr;
	if (!IsValid(HeldComponent))
	{
		return false;
	}
	// 조리가 시작된 뒤에는 재료가 손에서 사라져도 연타 안내를 유지한다.
	return State == EMeropiaCookingCuttingBoardState::IngredientPlaced
		? IsValid(PlacedItemActor)
		: State == EMeropiaCookingCuttingBoardState::Empty && ResolveCookingItemClass(HeldComponent) != nullptr;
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
	// CanCook은 도마 상태에도 의존하므로 상태가 바뀌면 하이라이트도 다시 계산한다.
	RefreshFocusHighlight();
}

void AMeropiaCookingCuttingBoardActor::UpdateGuideIconVisibility()
{
	if (IsValid(GuideIconWidget))
	{
		GuideIconWidget->SetVisibility(State != EMeropiaCookingCuttingBoardState::Empty);
	}
}
