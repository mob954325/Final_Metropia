/*
* [261110] 로딩 화면 커서 질의를 기본 화살표로 처리하고 매핑을 MetropiaGameViewportClient에 위임
* @date 2026-11-10
*/

#include "SMetropiaLoadingCursorBox.h"

#include "Input/CursorReply.h"
#include "Metropia/UI/MetropiaGameViewportClient.h"

void SMetropiaLoadingCursorBox::Construct(const FArguments& InArgs)
{
	ViewportClient = InArgs._ViewportClient;
	ChildSlot
	[
		InArgs._Content.Widget
	];
}

FCursorReply SMetropiaLoadingCursorBox::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	// 질의가 처리되어야 Slate가 OnMapCursor를 호출한다. 자식 위젯이 먼저 처리하면 그 커서 종류가 우선한다.
	return FCursorReply::Cursor(EMouseCursor::Default);
}

TOptional<TSharedRef<SWidget>> SMetropiaLoadingCursorBox::OnMapCursor(const FCursorReply& CursorReply) const
{
	if (UMetropiaGameViewportClient* Client = ViewportClient.Get())
	{
		return Client->MapCursor(Client->Viewport, CursorReply);
	}
	return TOptional<TSharedRef<SWidget>>();
}
