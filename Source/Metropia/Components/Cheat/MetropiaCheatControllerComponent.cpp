#include "MetropiaCheatControllerComponent.h"

#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/Actor/Item/FMetropiaItemCatalog.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"

UMetropiaCheatControllerComponent::UMetropiaCheatControllerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaCheatControllerComponent::BeginPlay()
{
	Super::BeginPlay();

	// 로컬 컨트롤러에서만 대시보드에 등록
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (IsValid(PC) && PC->IsLocalController())
	{
		RegisterCheats();
	}
}

void UMetropiaCheatControllerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnregisterCheats();
	Super::EndPlay(EndPlayReason);
}

void UMetropiaCheatControllerComponent::RegisterCheats()
{
	GiveItemIdVar = dbg::make_var<FString>(FString(), "/Metropia/Items/Item Id", dbg::TextBox<FString>());
	GiveItemSignal.Emplace(dbg::make_signal("/Metropia/Items/Give Item"));
	GiveItemConn = dbg::connect(GiveItemSignal.GetValue(), [this]()
	{
		GiveItemById(FName(*dbg::value(GiveItemIdVar)));
	});
}

void UMetropiaCheatControllerComponent::UnregisterCheats()
{
	GiveItemConn.disconnect();
	GiveItemSignal.Reset();
	GiveItemIdVar = {};
}

void UMetropiaCheatControllerComponent::GiveItemById(FName ItemId)
{
	if (ItemId.IsNone())
	{
		return;
	}

	AMetropiaPlayerController* PC = Cast<AMetropiaPlayerController>(GetOwner());
	if (!IsValid(PC))
	{
		return;
	}

	UInv_InventoryComponent* Inventory = PC->GetPlayerInventoryComponent();
	if (!IsValid(Inventory))
	{
		return;
	}

	// ItemId → 카탈로그 Row → 아이템 BP 클래스
	if (!IsValid(ItemCatalogDataTable))
	{
		UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this, TEXT("GiveItemById::Catalog Not Found!!"));
		return;
	}

	const FMetropiaItemCatalog* Row = ItemCatalogDataTable->FindRow<FMetropiaItemCatalog>(
		ItemId, TEXT("UMetropiaCheatControllerComponent::GiveItemById"));
	if (!Row || !Row->ItemActorClass)
	{
		UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this, TEXT("GiveItemById::Catalog Not Valid or Item Not Found!!"));
		return;
	}

	UWorld* World = PC->GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	// 아이템 액터를 스폰해서 월드 픽업과 동일한 경로(TryAddItem)로 지급한다.
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = PC;
	AActor* SpawnedActor = World->SpawnActor<AActor>(
		Row->ItemActorClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!IsValid(SpawnedActor))
	{
		return;
	}

	UInv_ItemComponent* ItemComp = SpawnedActor->FindComponentByClass<UInv_ItemComponent>();
	if (!IsValid(ItemComp))
	{
		SpawnedActor->Destroy();
		return;
	}

	// 성공하면 PickedUp()이 SpawnedActor를 Destroy한다.
	Inventory->TryAddItem(ItemComp);

	// 인벤토리 UI 미생성/공간 부족 등으로 안 주워졌으면 월드에 남은 액터를 정리한다.
	if (IsValid(SpawnedActor))
	{
		SpawnedActor->Destroy();
	}
}
