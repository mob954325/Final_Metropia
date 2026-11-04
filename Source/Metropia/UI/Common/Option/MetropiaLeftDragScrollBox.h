/*
* [261102] 좌클릭 드래그 스크롤을 지원하는 옵션용 ScrollBox
* @date 2026-11-02
*/
#pragma once

#include "CoreMinimal.h"
#include "Components/ScrollBox.h"
#include "MetropiaLeftDragScrollBox.generated.h"

/** 빈 영역의 좌클릭 드래그로 스크롤하고 자식 컨트롤의 마우스 조작은 유지한다. */
UCLASS()
class METROPIA_API UMetropiaLeftDragScrollBox : public UScrollBox
{
	GENERATED_BODY()

public:
	UMetropiaLeftDragScrollBox(const FObjectInitializer& ObjectInitializer);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};
