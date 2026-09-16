/*
* [260904] 아이템 서칭 시스템: 탐색 가능한 인벤토리 그리드 신규 작성
* [260908] 루트 창 재오픈 시 탐색 상태 표시가 초기화되지 않던 문제로 시퀀스를 무상태 방식으로 교체
*/

/**
 * @date	2026-09-08
 */

#include "MetropiaSearchableInventoryGrid.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "MetropiaSearchableSlottedItem.h"
#include "TimerManager.h"

TArray<UMetropiaSearchableSlottedItem*> UMetropiaSearchableInventoryGrid::CollectSlottedItems() const
{
	TArray<UMetropiaSearchableSlottedItem*> Result;

	if (!IsValid(WidgetTree))
	{
		return Result;
	}

	// CanvasPanel은 부모 UInv_InventoryGrid의 BindWidget 프로퍼티 이름이다.
	UCanvasPanel* Canvas = WidgetTree->FindWidget<UCanvasPanel>(TEXT("CanvasPanel"));
	if (!IsValid(Canvas))
	{
		return Result;
	}

	for (UWidget* Child : Canvas->GetAllChildren())
	{
		if (UMetropiaSearchableSlottedItem* SlottedItem = Cast<UMetropiaSearchableSlottedItem>(Child))
		{
			Result.Add(SlottedItem);
		}
	}

	return Result;
}

FReply UMetropiaSearchableInventoryGrid::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D ScreenPosition = InMouseEvent.GetScreenSpacePosition();

	for (const UMetropiaSearchableSlottedItem* SlottedItem : CollectSlottedItems())
	{
		if (!IsValid(SlottedItem) || SlottedItem->IsSearched())
		{
			continue;
		}

		// 미탐색 아이템 위를 눌렀다면 여기서 이벤트를 삼킨다.
		// 자식(슬롯 아이템, 그리드 슬롯)에게 전달되지 않고 버블 단계도 실행되지 않는다.
		if (SlottedItem->GetCachedGeometry().IsUnderLocation(ScreenPosition))
		{
			return FReply::Handled();
		}
	}

	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

UMetropiaSearchableSlottedItem* UMetropiaSearchableInventoryGrid::FindNextUnsearchedItem() const
{
	UMetropiaSearchableSlottedItem* Best = nullptr;

	// GridIndex 오름차순으로 하나씩 처리해야 하므로 최소 인덱스를 고른다.
	// 캔버스 자식 순서는 그리드 인덱스 순서와 무관하다.
	for (UMetropiaSearchableSlottedItem* SlottedItem : CollectSlottedItems())
	{
		if (!IsValid(SlottedItem) || SlottedItem->IsSearched())
		{
			continue;
		}

		if (!Best || SlottedItem->GetGridIndex() < Best->GetGridIndex())
		{
			Best = SlottedItem;
		}
	}

	return Best;
}

void UMetropiaSearchableInventoryGrid::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 이미 한 아이템을 탐색 중이면 끝날 때까지 기다린다.
	if (World->GetTimerManager().IsTimerActive(SearchTimerHandle))
	{
		return;
	}

	// 상태를 캐싱하지 않고 매 틱 현재 상태만 본다.
	// 창을 닫는 동안 틱이 멈춰 전이를 놓쳐도 다시 열리면 스스로 이어간다.
	if (UMetropiaSearchableSlottedItem* NextItem = FindNextUnsearchedItem())
	{
		BeginSearchOn(NextItem);
	}
}

void UMetropiaSearchableInventoryGrid::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SearchTimerHandle);
	}
	CurrentSearchingItem = nullptr;

	Super::NativeDestruct();
}

void UMetropiaSearchableInventoryGrid::BeginSearchOn(UMetropiaSearchableSlottedItem* Item)
{
	CurrentSearchingItem = Item;

	const float SearchTime = Item->GetSearchTime();
	if (SearchTime <= KINDA_SMALL_NUMBER)
	{
		// 탐색 시간이 없으면 타이머 없이 즉시 완료한다. 다음 아이템은 다음 틱이 찾는다.
		Item->MarkSearched();
		Item->ApplySearchVisual();
		CurrentSearchingItem = nullptr;
		return;
	}

	Item->BeginSearch();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			SearchTimerHandle, this, &ThisClass::OnSearchTimerFinished, SearchTime, false);
	}
}

void UMetropiaSearchableInventoryGrid::OnSearchTimerFinished()
{
	UMetropiaSearchableSlottedItem* Item = CurrentSearchingItem.Get();
	CurrentSearchingItem = nullptr;

	if (!IsValid(Item))
	{
		return;
	}

	// 창이 닫히면 ClearGridItems가 슬롯 아이템을 캔버스에서 떼어낸다.
	// 타이머는 월드 타이머라 창이 닫혀도 계속 돌기 때문에 여기서 걸러야 한다.
	// 진행 중이던 아이템을 완료 처리하지 않으므로 다음에 열 때 처음부터 다시 탐색한다.
	if (!Item->GetParent())
	{
		Item->CancelSearch();
		return;
	}

	Item->MarkSearched();
	Item->ApplySearchVisual();
}
