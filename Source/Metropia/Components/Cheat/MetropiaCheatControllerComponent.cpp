/*
* [261112] bool 체크박스로 제어하는 플레이어 무적 치트 추가
* @date 2026-11-12
*/
/*
* [261106] 옵션 위젯 일반/고급 그래픽 탭 전환 활성화 체크박스 치트 추가 (기본 false)
*/
// @date 2026-11-06
/*
* [261006] 퀘스트 테스트 치트 추가 (발급 / 진행 +1 / 제거)
*/
// @date 2026-10-06
#include "MetropiaCheatControllerComponent.h"

#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/Actor/Item/FMetropiaItemCatalog.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/MetropiaPlayerController.h"

dbg::var<bool> UMetropiaCheatControllerComponent::OptionTabSwitchVar =
	dbg::make_var<bool>(false, "/Metropia/Option/Enable Option Tab Switch", dbg::Toggle<bool>());

dbg::var<bool> UMetropiaCheatControllerComponent::PlayerInvincibilityVar =
	dbg::make_var<bool>(false, "/Metropia/Player/Invincibility", dbg::Toggle<bool>());

UMetropiaCheatControllerComponent::UMetropiaCheatControllerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UMetropiaCheatControllerComponent::IsOptionTabSwitchEnabled()
{
	return dbg::value(OptionTabSwitchVar);
}

bool UMetropiaCheatControllerComponent::IsPlayerInvincibilityEnabled()
{
	return dbg::value(PlayerInvincibilityVar);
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

	// 퀘스트 테스트용. 기본 ID는 DT_QuestData의 테스트 퀘스트.
	QuestIdVar = dbg::make_var<FString>(FString(TEXT("Quest_Vegetable")), "/Metropia/Quest/Quest Id", dbg::TextBox<FString>());
	IssueQuestSignal.Emplace(dbg::make_signal("/Metropia/Quest/Issue Quest"));
	IssueQuestConn = dbg::connect(IssueQuestSignal.GetValue(), [this]()
	{
		UMetropiaQuestFunctionLibrary::IssueQuest(this, FName(*dbg::value(QuestIdVar)));
	});
	AddQuestProgressSignal.Emplace(dbg::make_signal("/Metropia/Quest/Add Progress"));
	AddQuestProgressConn = dbg::connect(AddQuestProgressSignal.GetValue(), [this]()
	{
		UMetropiaQuestFunctionLibrary::AddQuestProgress(this, FName(*dbg::value(QuestIdVar)), 1);
	});
	RemoveQuestSignal.Emplace(dbg::make_signal("/Metropia/Quest/Remove Quest"));
	RemoveQuestConn = dbg::connect(RemoveQuestSignal.GetValue(), [this]()
	{
		UMetropiaQuestFunctionLibrary::RemoveQuest(this, FName(*dbg::value(QuestIdVar)));
	});
}

void UMetropiaCheatControllerComponent::UnregisterCheats()
{
	GiveItemConn.disconnect();
	GiveItemSignal.Reset();
	GiveItemIdVar = {};

	IssueQuestConn.disconnect();
	AddQuestProgressConn.disconnect();
	RemoveQuestConn.disconnect();
	IssueQuestSignal.Reset();
	AddQuestProgressSignal.Reset();
	RemoveQuestSignal.Reset();
	QuestIdVar = {};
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
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("GiveItemById::Catalog Not Found!!"));
		return;
	}

	const FMetropiaItemCatalog* Row = ItemCatalogDataTable->FindRow<FMetropiaItemCatalog>(
		ItemId, TEXT("UMetropiaCheatControllerComponent::GiveItemById"));
	if (!Row || !Row->ItemActorClass)
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("GiveItemById::Catalog Not Valid or Item Not Found!!"));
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
