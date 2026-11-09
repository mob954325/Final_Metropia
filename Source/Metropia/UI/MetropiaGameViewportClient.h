/*
* [261105] 일반 커서 PNG를 런타임 동적 브러시로 로드하도록 변경
* [261105] 일반 및 위젯 커서에 프로젝트 해상도별 UI 배율 적용
* @date 2026-11-05
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonGameViewportClient.h"
#include "MetropiaGameViewportClient.generated.h"

struct FSlateDynamicImageBrush;
class SWidget;

UCLASS()
class METROPIA_API UMetropiaGameViewportClient : public UCommonGameViewportClient
{
	GENERATED_BODY()

public:
	virtual TOptional<TSharedRef<SWidget>> MapCursor(FViewport* InViewport, const FCursorReply& CursorReply) override;

private:
	float GetCursorDPIScale() const;
	TSharedRef<SWidget> GetDefaultArrowCursor();

	TSharedPtr<FSlateDynamicImageBrush> DefaultArrowBrush;
	TSharedPtr<SWidget> DefaultArrowCursor;
	TSharedPtr<SWidget> ScaledCursor;
	TWeakPtr<SWidget> ScaledCursorSource;
};
