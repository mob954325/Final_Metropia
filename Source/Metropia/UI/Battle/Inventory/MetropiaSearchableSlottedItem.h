/*
* [260904] 아이템 서칭 시스템: 탐색 가능한 슬롯 아이템 위젯 신규 작성
*/

/**
 * @brief	탐색(서칭) 상태를 표현하는 슬롯 아이템 위젯
 * @details	플러그인의 UInv_SlottedItem을 상속한다.
 *			탐색 전에는 커버 아이콘만 보이고, 탐색이 끝나면 실제 아이콘으로 교체된다.
 *			입력 차단은 이 위젯이 아니라 부모인 UMetropiaSearchableInventoryGrid가
 *			Preview 단계에서 수행한다.
 * @date	2026-09-04
 */

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"

#include "MetropiaSearchableSlottedItem.generated.h"

class UImage;
class UWidgetAnimation;
class UTextBlock;

// 반환 타입으로만 쓰므로 전방 선언으로 충분하다. 실제 정의는 cpp에서 include한다.
struct FMetropiaItemSearchFragment;

UCLASS()
class METROPIA_API UMetropiaSearchableSlottedItem : public UInv_SlottedItem
{
	GENERATED_BODY()

public:
	// 위젯이 트리에 들어오는 시점에 스스로 탐색 시각 상태를 칠한다.
	// 그리드가 대신 칠해 주던 구조에서는 루트 창 재오픈 시 초기화가 누락됐다.
	virtual void NativeConstruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

	/**
	 * @brief	탐색 애니메이션 재생속도를 계산한다.
	 * @details	애니메이션이 정확히 SearchTime 동안 1회 재생되도록 AnimLength / SearchTime을 쓴다.
	 *			둘 중 하나라도 0 이하면 계산이 불가능하므로 1.0을 반환한다.
	 */
	static float CalculateSearchPlayRate(float AnimLength, float SearchTime);

	// Fragment가 없으면 true. 탐색 대상이 아닌 아이템은 처음부터 조작 가능해야 한다.
	bool IsSearched() const;

	// Fragment가 없으면 0 반환.
	float GetSearchTime() const;

	// 탐색 애니메이션을 SearchTime에 맞춘 속도로 1회 재생한다.
	void BeginSearch();

	// 애니메이션만 멈춘다. Fragment의 bSearched는 건드리지 않으므로 다음에 다시 탐색한다.
	void CancelSearch();

	// Fragment의 bSearched를 true로 만든다.
	void MarkSearched();

	// 현재 탐색 상태에 맞춰 두 아이콘의 Visibility를 맞춘다.
	void ApplySearchVisual();
	
private:
	FMetropiaItemSearchFragment* FindSearchFragmentMutable() const;
	const FMetropiaItemSearchFragment* FindSearchFragment() const;

	// 미탐색 커버 아이콘.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_UnsearchedIcon;
	
	// 스캔라인.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_ScanLine;

	// 탐색 진행 애니메이션.
	UPROPERTY(meta = (BindWidgetAnim), Transient)
	TObjectPtr<UWidgetAnimation> Animation_Searching;
};
