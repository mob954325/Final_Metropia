#include "MetropiaLootableActor.h"

#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionIconComponent.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"

AMetropiaLootableActor::AMetropiaLootableActor()
{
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

	if (InteractionIconComponent)
	{
		InteractionIconComponent->SetInteractionAvailable(true);		
	}
}

bool AMetropiaLootableActor::TryWorldInteract_Implementation(AActor* Interactor)
{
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
