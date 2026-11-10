/*
* [261109] 게임 완료 판정에 벽 교체 비용(AdditionalTargetMoney) 차감 예정분을 포함
* @date 2026-11-09
* [261106] 장사 시작 환경음을 AMB_Kitchen에서 지하철 환경음(AMB_Subway)으로 변경
* [261106] 영업 시작·종료·정산·중복 통지 차단 진단 로그 추가
* [261106] 수익 정산과 퀘스트 이벤트를 실제 영업 종료 시 처리하고 종료 버튼 중복 통지 방지
* @date 2026-11-06
* [261105] 영업 종료 시 개별 퀘스트 ID 대신 플로우 이벤트 통지
* @date 2026-11-05
* [261022] 영업 종료 버튼의 게임 완료 확정에서 진행 초기화를 분리, 완료 연출 후 FinishGameCompletion으로 초기화
* [261020] 플레이 테스트용 재료 재고 999 채우기 옵션(bUnlimitedIngredientStock) 추가
* [261020] 요리 레벨의 상호작용 DT 초기화 컴포넌트(InteractionDataInitializerComponent)와 BeginPlay 초기화 호출 제거
* [261016] 설정된 아이템 카탈로그의 DisplayName을 주문 UI에 제공
* [261015] 영업 종료 시 금액 초기화 전에 설정된 상호작용 퀘스트 완료 통지
* [261006] 요리 레벨 시작 BGM을 BGM_Cooking_Before로 변경
* [261006] 요리 레벨에서도 DT_InteractionData가 적용되도록 상호작용 DT 초기화 컴포넌트 추가
* @date 2026-10-06
*/
// @date 2026-10-15

#include "MeropiaCookingGameMode.h"
#include "Metropia/Components/Cooking/MetropiaCookingCoinRewardComponent.h"

#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "ItemSubsystem/Inv_ItemSubsystemTypes.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingClockSubsystem.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Metropia/Quest/MetropiaQuestLog.h"

namespace MeropiaCookingGameMode_Private
{
	// 하루를 아주 짧게 설정해도 타이머가 프레임당 수십 번 도는 일이 없도록 하한을 둔다.
	constexpr float MinClockTimerRate = 0.01f;

	// bUnlimitedIngredientStock가 켜졌을 때 재료별로 채우는 재고 개수.
	constexpr int32 PlayTestIngredientStock = 999;
}

AMeropiaCookingGameMode::AMeropiaCookingGameMode()
{
	CoinRewardComponent = CreateDefaultSubobject<UMetropiaCookingCoinRewardComponent>(TEXT("CoinRewardComponent"));
}

void AMeropiaCookingGameMode::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	
	// 생성자가 에셋의 초기화를 FObjectFinder를 통해 하드코딩된 경로로 찾고있었다. 참조를 쓰도록 변경하였다. (성근 : 260804)
	if (!IsValid(ItemCatalogDataTable))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("PostInit::ItemCatalog Not Exist!!"));
	}
}

FText AMeropiaCookingGameMode::FindItemName(FName ItemId) const
{
	const FInv_ItemCatalogRow* ItemRow = IsValid(ItemCatalogDataTable) && !ItemId.IsNone()
		? ItemCatalogDataTable->FindRow<FInv_ItemCatalogRow>(ItemId, TEXT("CookingOrderName"), false) : nullptr;
	return ItemRow ? ItemRow->DisplayName : FText::GetEmpty();
}

/**
 * @brief 아이템 데이터베이스 (FInv_ItemCatalogRow)를 읽고 ItemId 값에 맞는 아이템의 가격을 가져옵니다.
 * @author 이성호
 * @param ItemId 아이템 데이터베이스
 * @return 아이템 가격 
 */
int32 AMeropiaCookingGameMode::FindItemPrice(FName ItemId) const
{
	if (!IsValid(ItemCatalogDataTable))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingGameMode::FindItemPrice ItemCatalogDataTable is not set. ItemId=%s"),
			*ItemId.ToString());
		return 0;
	}

	if (ItemId.IsNone())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingGameMode::FindItemPrice ItemId is None."));
		return 0;
	}

	const FInv_ItemCatalogRow* ItemRow = ItemCatalogDataTable->FindRow<FInv_ItemCatalogRow>(
		ItemId,
		TEXT("AMeropiaCookingGameMode::FindItemPrice"),
		false);
	if (!ItemRow)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingGameMode::FindItemPrice catalog row was not found. ItemId=%s"),
			*ItemId.ToString());
		return 0;
	}

	if (ItemRow->Price < 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingGameMode::FindItemPrice negative price was clamped to zero. ItemId=%s Price=%d"),
			*ItemId.ToString(),
			ItemRow->Price);
	}

	return FMath::Max(0, ItemRow->Price);
}

void AMeropiaCookingGameMode::StartPlay()
{
	// 모든 액터의 시작 이벤트보다 먼저 방문을 기록하고 중복 시작은 무시한다.
	if (!GetWorld()->GetBegunPlay())
	{
		if (UMetropiaGameProgressSubsystem* Progress = GetProgressSubsystem())
		{
			Progress->RegisterCookingLevelVisit();
		}
	}

	Super::StartPlay();
}

void AMeropiaCookingGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UMeropiaCookingClockSubsystem* Clock = GetClockSubsystem())
	{
		Clock->SetBusinessHours(OpenHour, CloseHour);

		if (bResetTimeOfDayOnLevelStart)
		{
			Clock->ResetTimeOfDay();
		}
	}

	if (bUnlimitedIngredientStock)
	{
		FillIngredientStockForPlayTest();
	}

	StartClock();

	UMetropiaSoundFunctionLibrary::PlayBGM(this, MetropiaCookingSoundIds::BGM_Before);
	UMetropiaSoundFunctionLibrary::PlayAMB(this, MetropiaCookingSoundIds::AMB_Subway);
}

/**
 * @brief 재료 3종의 재고가 999보다 적으면 999가 되도록 채운다.
 * @details 서브시스템에 설정 API가 없어 AddStock으로 부족분만 더한다. 이미 999 이상이면 그대로 둔다.
 *          AddStock이 OnStockChanged를 방송하므로 스포너의 재고 표시도 함께 갱신된다.
 */
void AMeropiaCookingGameMode::FillIngredientStockForPlayTest() const
{
	UGameInstance* OwningGameInstance = GetGameInstance();
	UMeropiaCookingIngredientStockSubsystem* Stock = IsValid(OwningGameInstance)
		? OwningGameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>() : nullptr;
	if (!IsValid(Stock))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("MeropiaCookingGameMode : IngredientStockSubsystem is unavailable, the play test stock was not filled."));
		return;
	}

	for (const EMeropiaCookingIngredientType Type : {
		EMeropiaCookingIngredientType::Vegetable,
		EMeropiaCookingIngredientType::Meat,
		EMeropiaCookingIngredientType::Ectoplasm })
	{
		Stock->AddStock(Type, MeropiaCookingGameMode_Private::PlayTestIngredientStock);
	}
}

void AMeropiaCookingGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CoinRewardComponent->FlushPendingRewards();
	StopClock();

	UMetropiaSoundFunctionLibrary::StopBGM(this);
	UMetropiaSoundFunctionLibrary::StopAMB(this);

	Super::EndPlay(EndPlayReason);
}

void AMeropiaCookingGameMode::AddScore(int32 Amount)
{
	Score += Amount;
	UE_LOG(LogTemp, Display, TEXT("Score up : %d"), Score);

	// OnMoneyChanged와 대칭으로 둔다. 지금 구독자는 없지만, 점수 UI가 생길 때
	// 호출부를 찾아다니지 않아도 되도록 여기서 한 번만 알린다.
	OnScoreChanged.Broadcast(Score, Amount);
}

FMetropiaCookingItemSales& AMeropiaCookingGameMode::FindOrAddItemSales(FName ItemId)
{
	if (FMetropiaCookingItemSales* Existing = ItemSales.FindByPredicate(
		[ItemId](const FMetropiaCookingItemSales& Sales) { return Sales.ItemId == ItemId; }))
	{
		return *Existing;
	}

	FMetropiaCookingItemSales& Sales = ItemSales.AddDefaulted_GetRef();
	Sales.ItemId = ItemId;
	const FInv_ItemCatalogRow* Row = IsValid(ItemCatalogDataTable)
		? ItemCatalogDataTable->FindRow<FInv_ItemCatalogRow>(ItemId, TEXT("CookingResult"), false) : nullptr;
	Sales.DisplayName = Row && !Row->DisplayName.IsEmpty() ? Row->DisplayName : FText::FromName(ItemId);
	return Sales;
}

void AMeropiaCookingGameMode::ResetItemSales(const TArray<FMetropiaCookingOrderDef>& Orders)
{
	bBusinessFinishedNotified = false;
	UE_LOG(LogMetropiaQuest, Log, TEXT("[BusinessStart] result=READY ownedMoney=%d world=%s"), GetMoney(), *GetNameSafe(GetWorld()));
	ItemSales.Reset();
	for (const FMetropiaCookingOrderDef& Order : Orders)
	{
		const AMetropiaItemActor* DefaultItem = Order.ItemActor.GetDefaultObject();
		if (!IsValid(DefaultItem) || !IsValid(DefaultItem->GetItemComponent()))
		{
			continue;
		}
		const FInv_ItemManifest Manifest = DefaultItem->GetItemComponent()->GetItemManifest();
		const FInv_ItemBridgeFragment* Bridge = Manifest.GetFragmentOfType<FInv_ItemBridgeFragment>();
		if (Bridge && !Bridge->GetExternalItemId().IsNone())
		{
			FindOrAddItemSales(Bridge->GetExternalItemId());
		}
	}
}

void AMeropiaCookingGameMode::RecordItemSale(FName ItemId, int32 SalePrice)
{
	if (ItemId.IsNone())
	{
		return;
	}
	FMetropiaCookingItemSales& Sales = FindOrAddItemSales(ItemId);
	++Sales.SoldCount;
	// 종료 시점의 단가가 아닌 실제 판매 시점의 금액을 누적한다.
	Sales.EarnedMoney += FMath::Max(0, SalePrice);
}

void AMeropiaCookingGameMode::SetMoney(int32 NewMoney)
{
	UMetropiaGameProgressSubsystem* Progress = GetProgressSubsystem();
	if (!IsValid(Progress))
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooking SetMoney: GameProgressSubsystem is unavailable."));
		return;
	}

	const int32 PreviousMoney = Progress->GetMoney();
	if (PreviousMoney == NewMoney)
	{
		return;
	}

	Progress->SetMoney(NewMoney);
	OnMoneyChanged.Broadcast(NewMoney, NewMoney - PreviousMoney);
}

int32 AMeropiaCookingGameMode::GetMoney() const
{
	const UMetropiaGameProgressSubsystem* Progress = GetProgressSubsystem();
	return IsValid(Progress) ? Progress->GetMoney() : 0;
}

UMetropiaGameProgressSubsystem* AMeropiaCookingGameMode::GetProgressSubsystem() const
{
	UGameInstance* OwningGameInstance = GetGameInstance();
	return IsValid(OwningGameInstance)
		? OwningGameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>() : nullptr;
}

void AMeropiaCookingGameMode::NotifyBusinessFinished()
{
	UE_LOG(LogMetropiaQuest, Log, TEXT("[BusinessEnd] result=RECEIVED alreadyNotified=%d ownedMoney=%d world=%s"),
		bBusinessFinishedNotified, GetMoney(), *GetNameSafe(GetWorld()));
	if (bBusinessFinishedNotified)
	{
		UE_LOG(LogMetropiaQuest, Log, TEXT("[BusinessEnd] result=SKIP reason=AlreadyNotified"));
		return;
	}
	UMetropiaGameProgressSubsystem* Progress = GetProgressSubsystem();
	if (!IsValid(Progress))
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[BusinessEnd] result=FAIL reason=MissingProgressSubsystem"));
		return;
	}
	// 흡수된 판매 보상은 이미 소유금에 포함되어 있다. 남은 확정 보상만 지급해 수익을 중복 합산하지 않는다.
	const int32 MoneyBeforeSettlement = Progress->GetMoney();
	const int32 PendingRevenue = CoinRewardComponent->GetPendingRewardMoney();
	bBusinessFinishedNotified = true;
	CoinRewardComponent->FlushPendingRewards();
	int64 SalesRevenue = 0;
	for (const FMetropiaCookingItemSales& Sales : ItemSales)
	{
		SalesRevenue += Sales.EarnedMoney;
	}
	UE_LOG(LogMetropiaQuest, Log, TEXT("[Settlement] result=SUCCESS ownedBeforeFlush=%d pendingRevenue=%d totalMoney=%d salesRevenue=%lld note=SalesAlreadyIncludedInTotal"),
		MoneyBeforeSettlement, PendingRevenue, Progress->GetMoney(), SalesRevenue);
	UE_LOG(LogTemp, Log, TEXT("Cooking Business Settlement: owned=%d pendingRevenue=%d totalMoney=%d"),
		MoneyBeforeSettlement, PendingRevenue, Progress->GetMoney());
	// 미달 영업도 완료를 통지해 반복 분기로 보낸다. 결과창 표시와 업그레이드 지출 전에 확정한다.
	UMetropiaQuestFunctionLibrary::NotifyQuestFlowEvent(this, EMetropiaQuestFlowEvent::BusinessFinished);
}

bool AMeropiaCookingGameMode::TryCompleteGameAfterBusiness()
{
	// 기존 호출자도 정산을 보장하되 이미 종료된 영업의 이벤트를 다음 퀘스트에 다시 적용하지 않는다.
	NotifyBusinessFinished();
	UMetropiaGameProgressSubsystem* Progress = GetProgressSubsystem();
	if (!IsValid(Progress))
	{
		return false;
	}

	// 벽 교체 비용은 연출이 끝날 때 차감되므로, 이번에 차감될 예정이면 차감 뒤 잔액이 목표를 넘는지로 판정한다.
	// 이미 처리됐다면 소지금에 차감이 반영되어 있어 목표액을 그대로 쓴다.
	int32 RequiredMoney = CompletionTargetMoney;
	if (!Progress->IsAdditionalGoalProcessed()
		&& (Progress->IsAdditionalGoalPending() || Progress->GetMoney() >= AdditionalTargetMoney))
	{
		RequiredMoney += AdditionalTargetMoney;
	}
	if (!Progress->TryCompleteGame(RequiredMoney))
	{
		return false;
	}

	// 소지금과 진행 정보는 완료 연출이 끝난 뒤 FinishGameCompletion에서 초기화한다.
	StopClock();
	return true;
}

void AMeropiaCookingGameMode::FinishGameCompletion()
{
	UMetropiaGameProgressSubsystem* Progress = GetProgressSubsystem();
	if (IsValid(Progress))
	{
		Progress->ResetProgress();
	}
}

UMeropiaCookingClockSubsystem* AMeropiaCookingGameMode::GetClockSubsystem() const
{
	UGameInstance* OwningGameInstance = GetGameInstance();
	return IsValid(OwningGameInstance) ? OwningGameInstance->GetSubsystem<UMeropiaCookingClockSubsystem>() : nullptr;
}

/**
 * @brief 게임 내 1분마다 한 번 도는 루프 타이머를 건다.
 * @details AMetropiaDungeonGameMode::SetBoardTimer()와 같은 패턴(CreateWeakLambda + 루프 타이머)이다.
 *          매 발화마다 정확히 1분씩만 올리므로 하루 길이를 어떻게 잡아도 시각이 어긋나 누적되지 않는다.
 */
void AMeropiaCookingGameMode::StartClock()
{
	StopClock();

	if (RealSecondsPerGameDay <= 0.f)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("MeropiaCookingGameMode : RealSecondsPerGameDay is %.2f, the cooking clock stays paused."),
			RealSecondsPerGameDay);
		return;
	}

	if (GetClockSubsystem() == nullptr)
	{
		UE_LOG(LogTemp, Error,
			TEXT("MeropiaCookingGameMode : MeropiaCookingClockSubsystem is unavailable, the cooking clock stays paused."));
		return;
	}

	const float SecondsPerGameMinute = FMath::Max(
		RealSecondsPerGameDay / static_cast<float>(UMeropiaCookingClockSubsystem::MinutesPerDay),
		MeropiaCookingGameMode_Private::MinClockTimerRate);

	GetWorldTimerManager().SetTimer(
		ClockTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (UMeropiaCookingClockSubsystem* Clock = GetClockSubsystem())
			{
				Clock->AdvanceMinutes(1);
			}
		}),
		SecondsPerGameMinute,
		true);
}

void AMeropiaCookingGameMode::StopClock()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ClockTimerHandle);
	}
}
