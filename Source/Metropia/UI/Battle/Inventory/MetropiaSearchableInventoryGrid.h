/*
* [260904] 아이템 서칭 시스템: 탐색 가능한 인벤토리 그리드 신규 작성
* [260908] 루트 창 재오픈 시 탐색 상태 표시가 초기화되지 않던 문제로 시퀀스를 무상태 방식으로 교체
*/

/**
 * @brief	탐색(서칭)을 수행하는 루트 전용 인벤토리 그리드
 * @details	플러그인의 UInv_InventoryGrid를 상속한다. 플러그인은 수정하지 않는다.
 *
 *			입력 차단은 NativeOnPreviewMouseButtonDown에서 수행한다.
 *			Slate의 Preview 이벤트는 root -> leaf로 터널링하므로(FEventRouter::FTunnelPolicy),
 *			자식인 슬롯 아이템과 그리드 슬롯보다 이 그리드가 먼저 이벤트를 받는다.
 *			여기서 Handled를 반환하면 버블 단계 자체가 실행되지 않아
 *			슬롯 아이템 클릭 경로와 Inv_InventoryGrid.cpp:1567의 그리드 슬롯
 *			우회 경로가 동시에 차단된다.
 *
 *			탐색 시퀀스는 상태를 캐싱하지 않는다. 루트 창이 닫히면 위젯이 Collapsed가 되어
 *			NativeTick이 멈추므로, 닫힘 전이를 관측할 방법이 없다. 캐시한 값은
 *			닫기 전과 재오픈 후가 같아 변화를 판정할 수 없다.
 *			그래서 매 틱 현재 상태만 보고 "타이머가 놀고 있는데 미탐색 아이템이 있으면
 *			그것을 탐색한다"는 규칙으로 동작한다. 관측이 끊겨도 스스로 복구된다.
 * @date	2026-09-08
 */

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/Spatial/Inv_InventoryGrid.h"

#include "MetropiaSearchableInventoryGrid.generated.h"

class UMetropiaSearchableSlottedItem;

UCLASS()
class METROPIA_API UMetropiaSearchableInventoryGrid : public UInv_InventoryGrid
{
	GENERATED_BODY()

public:
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

protected:
	/**
	 * @brief	이 그리드에 표시된 탐색 대상 슬롯 아이템을 모은다. 순서는 보장하지 않는다.
	 * @details	부모의 SlottedItems TMap이 private이므로 WidgetTree로 우회한다.
	 *			CanvasPanel은 부모의 BindWidget 프로퍼티라 BP에 반드시 그 이름으로 존재한다.
	 */
	TArray<UMetropiaSearchableSlottedItem*> CollectSlottedItems() const;

private:
	// 미탐색 아이템 중 GridIndex가 가장 작은 것. 없으면 nullptr.
	UMetropiaSearchableSlottedItem* FindNextUnsearchedItem() const;

	// 해당 아이템의 탐색을 시작한다. 탐색 시간이 없으면 타이머 없이 즉시 완료한다.
	void BeginSearchOn(UMetropiaSearchableSlottedItem* Item);

	// 타이머 만료 콜백. 아이템이 아직 그리드에 붙어 있을 때만 완료 처리한다.
	void OnSearchTimerFinished();

	// 지금 탐색 중인 아이템
	TWeakObjectPtr<UMetropiaSearchableSlottedItem> CurrentSearchingItem;

	FTimerHandle SearchTimerHandle;
};
