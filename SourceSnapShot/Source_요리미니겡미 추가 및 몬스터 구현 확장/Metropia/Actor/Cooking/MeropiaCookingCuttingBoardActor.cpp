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
	
	DetectionVolume = CreateDefaultSubobject<USphereComponent>("DetectionVolume");
	DetectionVolume->SetupAttachment(SceneRoot);
	DetectionVolume->SetSphereRadius(60.f);
	DetectionVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DetectionVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	DetectionVolume->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	DetectionVolume->SetGenerateOverlapEvents(true);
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
	DetectionVolume->OnComponentBeginOverlap.AddDynamic(this, &AMeropiaCookingCuttingBoardActor::OnDetectionOverlap);

	// 아이콘은 로컬 시각 요소다. HasAuthority()로 가드하면 클라이언트에서 빈 아이콘이 남는다.
	RefreshGuideIcon();
	UpdateGuideIconVisibility();
}

bool AMeropiaCookingCuttingBoardActor::TryWorldInteract_Implementation(AActor* Interactor)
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

	switch (State)
	{
	case EMeropiaCookingCuttingBoardState::Empty:
		{
			// 선택 UI창 열기
			/*if (!HeldItemComponent->IsHolding())
			{
				APawn* InteractorPawn = Cast<APawn>(Interactor);
				AMeropiaCookingPlayerController* CookingController =
					IsValid(InteractorPawn) ? Cast<AMeropiaCookingPlayerController>(InteractorPawn->GetController()): nullptr;
				if (!IsValid(CookingController))
				{
					return false;
				}

				if (CookingController->IsCookingIngredientSelectionOpen())
				{
					CookingController->CloseCookingIngredientSelection();
					return true;
				}

				CookingController->OpenCookingIngredientSelection(
					this,
					RawIngredientTag,
					NSLOCTEXT(
						"MeropiaCooking",
						"CuttingBoardIngredientSelectionTitle",
						"손질할 재료"));
				return true;
			}*/
			
			// 기존 손에 잡은거 인터렉션
			AActor* PlacedActor = HeldItemComponent->TryPutDown(GetActorTransform());
			if (TryAcceptRawIngredient(PlacedActor))
			{
				return true;
			}

			HeldItemComponent->TryPickUp(PlacedActor);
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
				PlacedItemActor = nullptr;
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

void AMeropiaCookingCuttingBoardActor::OnDetectionOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (GetNetMode() == NM_Client 
		|| State != EMeropiaCookingCuttingBoardState::Empty 
		|| !IsValid(OtherActor))
	{
		return;
	}

	TryAcceptRawIngredient(OtherActor);
}

bool AMeropiaCookingCuttingBoardActor::CanAcceptItemType(
	const FGameplayTag ItemType) const
{
	return State == EMeropiaCookingCuttingBoardState::Empty
		&& ItemType.IsValid()
		&& (!RawIngredientTag.IsValid()
			|| ItemType.MatchesTag(RawIngredientTag));
}

bool AMeropiaCookingCuttingBoardActor::TryAcceptRawIngredient(AActor* ItemActor)
{
	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItemActor) || !IsValid(CookingItemActor->GetItemComponent()))
	{
		return false;
	}

	if (!CanAcceptItemType(
		CookingItemActor->GetItemComponent()->GetItemManifest().GetItemType()))
	{
		return false;
	}

	FVector ItemPosition = CuttingBoardMesh->GetComponentLocation() + ItemPositionOffset;
	
	CookingItemActor->SetPhysicsEnabled(false);
	CookingItemActor->SetActorLocation(ItemPosition);
	PlacedItemActor = CookingItemActor;
	SetState(EMeropiaCookingCuttingBoardState::IngredientPlaced);
	ChopProgress = 0;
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

	if (TryReplaceWithChoppedItem())
	{
		SetState(EMeropiaCookingCuttingBoardState::Chopped);
	}
	else if (!IsValid(PlacedItemActor))
	{
		PlacedItemActor = nullptr;
		ChopProgress = 0;
		SetState(EMeropiaCookingCuttingBoardState::Empty);
	}
	else
	{
		SetState(EMeropiaCookingCuttingBoardState::Failed);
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

	ReplacementItem->SetPhysicsEnabled(false);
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
