/*
* [260904] 아이템 서칭 시스템: 탐색 시간과 탐색 완료 여부를 담는 Fragment 신규 작성
*/

/**
 * @brief	아이템 탐색(서칭)에 필요한 값과 런타임 상태를 담는 Fragment
 * @details	Inventory 플러그인의 FInv_ItemFragment를 Metropia 모듈에서 상속한다.
 *			FInv_ItemManifest::GetFragmentOfType<T>()가 타입 검사만 수행하므로
 *			플러그인의 FragmentTags에 등록할 필요가 없다.
 * @date	2026-09-04
 */

#pragma once

#include "CoreMinimal.h"
#include "Items/Fragments/Inv_ItemFragment.h"

#include "MetropiaItemSearchFragment.generated.h"

USTRUCT(BlueprintType)
struct FMetropiaItemSearchFragment : public FInv_ItemFragment
{
	GENERATED_BODY()

	// 이 아이템 하나를 탐색하는 데 걸리는 시간(초)
	float GetSearchTime() const { return FMath::Max(0.f, SearchTime); }

	bool IsSearched() const { return bSearched; }
	void SetSearched(bool bInSearched) { bSearched = bInSearched; }

private:
	UPROPERTY(EditAnywhere, Category = "Inventory|Search", meta = (ClampMin = "0"))
	float SearchTime = 1.0f;

	// 런타임 상태. 아이템 인스턴스에 붙으므로 플레이어 인벤토리로 옮겨도 유지된다.
	UPROPERTY(VisibleAnywhere, Category = "Inventory|Search")
	bool bSearched = false;
};
