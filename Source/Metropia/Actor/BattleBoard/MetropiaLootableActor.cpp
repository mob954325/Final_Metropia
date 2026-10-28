/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
*/
// @date 2026-10-23
#include "MetropiaLootableActor.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"

#include <Metropia/Components/Interaction/MetropiaInteractionDataComponent.h>

#include "Components/BoxComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionIconComponent.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "Metropia/UI/Battle/BattleMainWidget.h"
#include "Metropia/UI/Battle/Loot/MetropiaLootNotificationListWidget.h"
#include "TimerManager.h"
#include "Components/SphereComponent.h"

AMetropiaLootableActor::AMetropiaLootableActor()
{
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

	bReplicates = true;

	RootScene = CreateDefaultSubobject<USceneComponent>("RootSceneComponent");
	SetRootComponent(RootScene);
	
	RootMesh = CreateDefaultSubobject<UStaticMeshComponent>("RootMeshComponent");
	RootMesh->SetupAttachment(RootComponent);	
	if (RootMesh)
	{
		RootMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		RootMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);		
	}

	PickupTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("PickupTrigger"));
	PickupTrigger->SetupAttachment(RootComponent);
	PickupTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupTrigger->SetGenerateOverlapEvents(true);
	
	InventoryComponent = CreateDefaultSubobject<UInv_InventoryComponent>("InventoryComponent");
	InteractionIconComponent = CreateDefaultSubobject<UMetropiaInteractionIconComponent>("InteractionIconComponent");
}

void AMetropiaLootableActor::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		ApplyInitialItemDropRates();
	}

	PickupTrigger->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnPickupBeginOverlap);
	PickupTrigger->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnPickupEndOverlap);
	InventoryComponent->OnItemAdded.AddDynamic(this, &ThisClass::OnLootItemAdded);
	InventoryComponent->OnItemRemoved.AddDynamic(this, &ThisClass::OnLootItemRemoved);

	// 루트 액터는 몬스터 사망 후 생성되므로 이미 생성된 전투 HUD에 알림 함수를 연결한다.
	APlayerController* LocalPlayer = GetWorld()->GetFirstPlayerController();
	AMetropiaHUD* BattleHUD = IsValid(LocalPlayer) ? Cast<AMetropiaHUD>(LocalPlayer->GetHUD()) : nullptr;
	UBattleMainWidget* BattleWidget = IsValid(BattleHUD) ? Cast<UBattleMainWidget>(BattleHUD->WidgetOverlay) : nullptr;
	UMetropiaLootNotificationListWidget* NotificationList = IsValid(BattleWidget)
		? BattleWidget->GetLootNotificationListWidget() : nullptr;
	if (IsValid(NotificationList))
	{
		OnItemAcquired.AddUniqueDynamic(NotificationList, &UMetropiaLootNotificationListWidget::AddAcquiredItem);
	}

	// 플레이어가 주머니 생성 위치에 이미 서 있는 경우에도 습득을 시도한다.
	TArray<AActor*> OverlappingActors;
	PickupTrigger->GetOverlappingActors(OverlappingActors, AMetropiaCharacter::StaticClass());
	for (AActor* OverlappingActor : OverlappingActors)
	{
		OnPickupBeginOverlap(PickupTrigger, OverlappingActor, nullptr, 0, false, FHitResult());
	}

	if (InteractionIconComponent)
	{
		InteractionIconComponent->SetInteractionAvailable(true);		
	}
}

void AMetropiaLootableActor::OnPickupBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!IsValid(Cast<AMetropiaCharacter>(OtherActor)))
	{
		return;
	}

	AMetropiaPlayerController* PlayerController =
		UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(OtherActor);
	if (!IsValid(PlayerController))
	{
		return;
	}

	if (HasAuthority())
	{
		LastPickupOverlapTime = GetWorld()->GetTimeSeconds();
		if (!GetWorldTimerManager().IsTimerActive(LootEmptyCheckTimerHandle))
		{
			GetWorldTimerManager().SetTimer(LootEmptyCheckTimerHandle, this, &ThisClass::DestroyIfEmpty, 0.25f, true);
		}
	}

	if (PlayerController->IsLocalController() && !bPickupDelayElapsed &&
		!GetWorldTimerManager().IsTimerActive(PickupDelayTimerHandle))
	{
		GetWorldTimerManager().SetTimer(PickupDelayTimerHandle, this, &ThisClass::BeginAutoPickupAfterDelay, PickUpDelayTime, false);
	}
}

void AMetropiaLootableActor::OnPickupEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AMetropiaPlayerController* PlayerController =
		UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(OtherActor);
	if (!IsValid(Cast<AMetropiaCharacter>(OtherActor)) || !IsValid(PlayerController) ||
		!PlayerController->IsLocalController() || PickupTrigger->IsOverlappingActor(OtherActor))
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PickupDelayTimerHandle);
	bPickupDelayElapsed = false;
}

void AMetropiaLootableActor::BeginAutoPickupAfterDelay()
{
	TArray<AActor*> OverlappingActors;
	PickupTrigger->GetOverlappingActors(OverlappingActors, AMetropiaCharacter::StaticClass());
	for (AActor* OverlappingActor : OverlappingActors)
	{
		const AMetropiaPlayerController* PlayerController =
			UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(OverlappingActor);
		if (IsValid(PlayerController) && PlayerController->IsLocalController())
		{
			bPickupDelayElapsed = true;
			TryAutoPickup();
			return;
		}
	}
}

void AMetropiaLootableActor::TryAutoPickup()
{
	if (bCanInteraction)
	{
		return; // KAN-840 : 픽업이 가능하면 자동 루팅 기능을 사용하지 않는다.
	}
	
	if (!bPickupDelayElapsed || !IsValid(PickupTrigger) || !IsValid(InventoryComponent))
	{
		return;
	}

	if (PendingPickupItem.IsValid())
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	PickupTrigger->GetOverlappingActors(OverlappingActors, AMetropiaCharacter::StaticClass());
	for (AActor* OverlappingActor : OverlappingActors)
	{
		AMetropiaPlayerController* PlayerController =
			UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(OverlappingActor);
		if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
		{
			continue;
		}

		UInv_InventoryComponent* PlayerInventory = PlayerController->GetPlayerInventoryComponent();
		UInv_InventoryBase* InventoryMenu = IsValid(PlayerInventory) ? PlayerInventory->GetInventoryMenu() : nullptr;
		if (!IsValid(InventoryMenu))
		{
			return;
		}

		for (UInv_InventoryItem* Item : InventoryComponent->GetAllItems())
		{
			if (!IsValid(Item))
			{
				continue;
			}

			const FInv_ItemManifest& ItemManifest = Item->GetItemManifest();
			if (ItemManifest.GetFragmentOfType<FInv_WeaponMeshFragment>() ||
				ItemManifest.GetFragmentOfType<FInv_WeaponAmmoFragment>())
			{
				continue;
			}

			const int32 StackCount = Item->IsStackable() ? FMath::Max(1, Item->GetTotalStackCount()) : 1;
			FInv_ItemManifest PickupManifest = ItemManifest;
			if (FInv_StackableFragment* StackFragment = PickupManifest.GetFragmentOfTypeMutable<FInv_StackableFragment>())
			{
				StackFragment->SetStackCount(StackCount);
			}

			UInv_ItemComponent* PickupProbe = NewObject<UInv_ItemComponent>(this);
			PickupProbe->InitItemManifest(MoveTemp(PickupManifest));
			if (InventoryMenu->HasRoomForItem(PickupProbe).TotalRoomToFill < StackCount)
			{
				continue;
			}

			// 공간이 있는 아이템을 하나씩 옮겨 그리드 갱신 후 다음 아이템을 판정한다.
			PendingPickupItem = Item;
			PlayerInventory->Server_TransferItemIntoStacks(InventoryComponent, Item);
			return;
		}
	}
}

void AMetropiaLootableActor::OnLootItemAdded(UInv_InventoryItem* Item)
{
	TryAutoPickup();
}

void AMetropiaLootableActor::OnLootItemRemoved(UInv_InventoryItem* Item)
{
	if (IsValid(Item))
	{
		const FInv_ItemManifest& Manifest = Item->GetItemManifest();
		const FInv_TextFragment* NameFragment = UMetropiaBlueprintFunctionLibrary::FindTextFragmentByTagOrNull(
			Manifest, FragmentTags::ItemNameFragment);
		const FText ItemName = NameFragment && !NameFragment->GetText().IsEmpty()
			? NameFragment->GetText() : FText::FromString(Manifest.GetItemType().ToString());
		const FInv_ImageFragment* IconFragment = UMetropiaBlueprintFunctionLibrary::FindIconFragmentOrNull(Manifest);
		UTexture2D* Icon = IconFragment ? IconFragment->GetIcon() : nullptr;
		const int32 Count = Item->IsStackable() ? Item->GetTotalStackCount() : 1;
		if (Count > 0)
		{
			OnItemAcquired.Broadcast(ItemName, Count, Icon);
		}
	}

	if (PendingPickupItem.Get() == Item)
	{
		PendingPickupItem.Reset();
	}

	// 아이템 이동으로 두 인벤토리의 복제가 반영된 뒤 남은 아이템을 판정한다.
	GetWorldTimerManager().SetTimer(PickupRetryTimerHandle, this, &ThisClass::TryAutoPickup, 0.1f, false);
}

void AMetropiaLootableActor::DestroyIfEmpty()
{
	if (!HasAuthority() || !IsValid(InventoryComponent))
	{
		return;
	}

	if (!bDestroyWhenEmpty)
	{
		GetWorldTimerManager().ClearTimer(LootEmptyCheckTimerHandle);
		return;
	}

	if (InventoryComponent->GetAllItems().IsEmpty())
	{
		Destroy();
		return;
	}

	TArray<AActor*> OverlappingActors;
	PickupTrigger->GetOverlappingActors(OverlappingActors, AMetropiaCharacter::StaticClass());
	if (!OverlappingActors.IsEmpty())
	{
		LastPickupOverlapTime = GetWorld()->GetTimeSeconds();
	}
	else if (GetWorld()->GetTimeSeconds() - LastPickupOverlapTime > 1.f)
	{
		GetWorldTimerManager().ClearTimer(LootEmptyCheckTimerHandle);
	}
}

bool AMetropiaLootableActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	// 상호작용 무시하기.
	if (!bCanInteraction)
	{
		return false;
	}
	
	if(InteractionIconComponent && !bIsLooted)
	{
		bIsLooted = true;		
		InteractionIconComponent->SetLooted(true);
		// todo 모든 아이템이 파밍되었으면 바꾸게 변경하기
	}
	
	if (!Interactor)
	{
		return false;
	}
	
	if (!IsValid(InventoryComponent))
	{
		return false;
	}
	
	// 루트 아이템 UI 열기
	UMetropiaInventoryControllerComponent* InventoryController = UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(Interactor);
	if (!IsValid(InventoryController))
	{
		return false;
	}

	InventoryController->OpenLootMenu(InventoryComponent);
	
	return true;
}

UInv_InventoryComponent* AMetropiaLootableActor::GetInventoryComponent() const
{
	return InventoryComponent;
}

int32 AMetropiaLootableActor::ResolveDropItemCount(const TArray<FDropItemTable>* DropTable, float RandomValue, int32 AvailableItemCount)
{
	if (AvailableItemCount <= 0)
	{
		return 0;
	}

	// 드랍 확률 Fragment가 없는 아이템은 설정된 수량을 모두 유지한다.
	if (!DropTable)
	{
		return AvailableItemCount;
	}

	float AccumulatedDropRate = 0.f;
	for (const FDropItemTable& TableEntry : *DropTable)
	{
		if (TableEntry.ItemDropRate <= 0.f)
		{
			continue;
		}

		AccumulatedDropRate += TableEntry.ItemDropRate;
		if (RandomValue < AccumulatedDropRate)
		{
			return FMath::Clamp(TableEntry.ItemCount, 0, AvailableItemCount);
		}
	}

	return 0;
}

void AMetropiaLootableActor::ApplyInitialItemDropRates()
{
	if (!IsValid(InventoryComponent))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaLootableActor::ApplyInitialItemDropRates: InventoryComponent is invalid."));
		return;
	}

	// RemoveItem으로 원본 배열이 변경되므로 복사본을 순회한다.
	const TArray<UInv_InventoryItem*> InitialItems = InventoryComponent->GetAllItems();
	for (UInv_InventoryItem* Item : InitialItems)
	{
		if (!IsValid(Item))
		{
			continue;
		}

		const FInv_ItemDropRateFragment* DropFragment = GetFragment<FInv_ItemDropRateFragment>(Item, FragmentTags::ItemDropRateFragment);
		TArray<FDropItemTable> DropTable;
		if (DropFragment)
		{
			DropTable = DropFragment->GetItemTable();
		}
		
		float RandValue = FMath::RandRange(0.0f, 100.f);
		float RateSum = 0.f; // 최대 확률로 사용할 합
		int32 TargetItemCount = 0;
		for (FDropItemTable& TableElement : DropTable)
		{
			if (TableElement.ItemDropRate <= 0.f)
			{
				continue;
			}

			RateSum += TableElement.ItemDropRate;

			if (RandValue < RateSum)
			{
				TargetItemCount = TableElement.ItemCount;
				break;
			}
		}

		if (TargetItemCount <= 0)
		{
			InventoryComponent->RemoveItem(Item);
			continue;
		}

		if (Item->IsStackable())
		{
			Item->SetTotalStackCount(TargetItemCount);
		}
	}
}
