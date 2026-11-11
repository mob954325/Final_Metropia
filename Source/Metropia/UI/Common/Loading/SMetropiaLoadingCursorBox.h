/*
* [261110] 로딩 화면에서도 게임 뷰포트와 같은 소프트웨어 커서(크기 배율 포함)를 쓰도록 커서 매핑을 위임하는 래퍼 추가
* @date 2026-11-10
*/
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UMetropiaGameViewportClient;

/**
 * @brief 로딩 화면 위젯을 감싸 커서 질의·매핑을 게임 뷰포트 클라이언트로 넘긴다.
 * @details MoviePlayer는 메인 창 내용을 로딩 화면으로 바꾸므로 SViewport가 경로에 없어 MapCursor가 호출되지 않는다.
 */
class SMetropiaLoadingCursorBox : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMetropiaLoadingCursorBox)
	{
	}
		SLATE_ARGUMENT(TWeakObjectPtr<UMetropiaGameViewportClient>, ViewportClient)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;
	virtual TOptional<TSharedRef<SWidget>> OnMapCursor(const FCursorReply& CursorReply) const override;

private:
	TWeakObjectPtr<UMetropiaGameViewportClient> ViewportClient;
};
